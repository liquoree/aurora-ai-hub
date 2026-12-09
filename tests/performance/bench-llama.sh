#!/bin/sh
set -eu

if [ "$#" -lt 3 ] || [ "$#" -gt 5 ]; then
    echo "usage: $0 BASE_SERVER OPTIMIZED_SERVER MODEL [THREADS] [REPEATS]" >&2
    exit 2
fi

base_server=$1
optimized_server=$2
model=$3
threads=${4:-4}
repeats=${5:-5}
case "$repeats" in
    ''|*[!0-9]*) echo "repeats must be a positive odd integer" >&2; exit 2 ;;
esac
if [ "$repeats" -lt 1 ] || [ $((repeats % 2)) -eq 0 ]; then
    echo "repeats must be a positive odd integer" >&2
    exit 2
fi
port=37699
work_dir=$(mktemp -d "${TMPDIR:-/tmp}/aurora-llama-bench.XXXXXX")

cleanup() {
    if [ -n "${server_pid:-}" ]; then
        kill "$server_pid" 2>/dev/null || true
        wait "$server_pid" 2>/dev/null || true
    fi
    rm -rf "$work_dir"
}
trap cleanup EXIT HUP INT TERM

run_candidate() {
    label=$1
    binary=$2
    samples="$work_dir/$label.times"
    log="$work_dir/$label.log"
    : > "$samples"

    echo "[$label] starting server"
    "$binary" -m "$model" -c 2048 -t "$threads" -ngl 0 -b 128 -ub 128 \
        --parallel 1 --host 127.0.0.1 --port "$port" >"$log" 2>&1 &
    server_pid=$!

    ready=0
    attempt=0
    while [ "$attempt" -lt 180 ]; do
        if curl -fsS "http://127.0.0.1:$port/health" >/dev/null 2>&1; then
            ready=1
            break
        fi
        if ! kill -0 "$server_pid" 2>/dev/null; then
            cat "$log" >&2
            echo "[$label] server exited before readiness" >&2
            return 1
        fi
        attempt=$((attempt + 1))
        sleep 1
    done
    if [ "$ready" -ne 1 ]; then
        cat "$log" >&2
        echo "[$label] server readiness timeout" >&2
        return 1
    fi

    payload=$(printf '{"prompt":"Write one concise sentence about local AI running on the device. Benchmark run %s.","n_predict":32,"temperature":0,"cache_prompt":false}' warmup)
    curl -fsS --max-time 180 -H 'Content-Type: application/json' \
        --data-binary "$payload" "http://127.0.0.1:$port/completion" >/dev/null

    i=1
    while [ "$i" -le "$repeats" ]; do
        payload=$(printf '{"prompt":"Write one concise sentence about local AI running on the device. Benchmark run %s.","n_predict":32,"temperature":0,"cache_prompt":false}' "$i")
        elapsed=$(curl -fsS --max-time 180 --output /dev/null --write-out '%{time_total}' \
            -H 'Content-Type: application/json' --data-binary "$payload" \
            "http://127.0.0.1:$port/completion")
        printf '%s\n' "$elapsed" >> "$samples"
        printf '  run %s: %s s\n' "$i" "$elapsed"
        i=$((i + 1))
    done

    median=$(sort -n "$samples" | awk -v n="$repeats" 'NR == int((n + 1) / 2) { print; exit }')
    printf '[%s] median: %s s (%s runs; 32-token cap; cache disabled)\n' \
        "$label" "$median" "$repeats"

    kill "$server_pid"
    wait "$server_pid" 2>/dev/null || true
    server_pid=
    sleep 2
}

if [ ! -x "$base_server" ] || [ ! -x "$optimized_server" ] || [ ! -f "$model" ]; then
    echo "both server files must be executable and model must exist" >&2
    exit 2
fi

run_candidate base "$base_server"
run_candidate optimized "$optimized_server"