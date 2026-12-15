#include "../../core/runtime/ModelMemory.h"
#include "../../core/runtime/RuntimeManager.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>
#include <QDebug>
#include <functional>
#include <limits>
#include <stdexcept>

namespace {
const qint64 GiB = qint64(1024) * 1024 * 1024;
void check(bool value, int line)
{
    if (!value) throw std::runtime_error(QString("check failed at line %1").arg(line).toStdString());
}
#define CHECK(value) check(bool(value), __LINE__)
void wait(const std::function<bool()> &condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 5000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    CHECK(condition());
}
ModelMemory::Snapshot ram(qint64 total, qint64 available)
{
    ModelMemory::Snapshot result;
    result.total = total;
    result.available = available;
    return result;
}
class TestRuntime : public LlamaRuntimeManager
{
public:
    using LlamaRuntimeManager::LlamaRuntimeManager;
    ModelMemory::Snapshot memory;
protected:
    ModelMemory::Snapshot memorySnapshot() const override { return memory; }
};
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (app.arguments().contains("--port")) {
        QTimer::singleShot(30000, &app, &QCoreApplication::quit);
        return app.exec();
    }
    try {
        const ModelMemory::Snapshot memory = ModelMemory::parseMeminfo(
                    "MemTotal: 4194304 kB\nMemFree: 524288 kB\nMemAvailable: 3145728 kB\nSwapFree: 8388608 kB\n");
        CHECK(memory.total == 4 * GiB && memory.available == 3 * GiB);
        CHECK(ModelMemory::parseMeminfo("MemTotal: 4096 kB\nMemFree: 1024 kB\n").available == 1024 * 1024);
        CHECK(ModelMemory::parseMeminfo("MemTotal: 4096 kB\nMemAvailable: 0 kB\n").available == 0);
        CHECK(ModelMemory::parseMeminfo("MemTotal: 4096 kB\nMemAvailable: 4097 kB\n").total < 0);
        CHECK(ModelMemory::parseMeminfo("MemTotal: 9223372036854775807 kB\nMemAvailable: 1 kB\n").total < 0);
        CHECK(ModelMemory::parseMeminfo("MemTotal: -2 kB\nMemAvailable: 1 kB\n").total < 0);
        CHECK(ModelMemory::parseMeminfo("MemTotal: 4 GB\nMemAvailable: 3 GB\n").total < 0);
        CHECK(ModelMemory::parseMeminfo(QByteArray()).total < 0);
        const ModelMemory::Snapshot cgroup = ModelMemory::applyCgroupLimits(memory, GiB, 3 * GiB / 4);
        CHECK(cgroup.total == GiB && cgroup.available == GiB / 4);
        CHECK(ModelMemory::applyCgroupLimits(memory, 0, GiB).total == memory.total);
        CHECK(ModelMemory::assess(GiB / 2, cgroup).value("status") == "too_large");
        CHECK(ModelMemory::assess(24 * GiB, memory).value("status") == "too_large");
        CHECK(!ModelMemory::assess(24 * GiB, memory).value("canStart").toBool());
        const QVariantMap fits = ModelMemory::assess(GiB / 4, memory);
        CHECK(fits.value("status") == "fits" && !fits.value("requiresConfirmation").toBool());
        CHECK(fits.value("reserveBytes").toString().toLongLong() >= GiB / 2);
        CHECK(fits.value("budgetBytes").toString().toLongLong() < memory.available);
        const QVariantMap caution = ModelMemory::assess(GiB, ram(4 * GiB, 5 * GiB / 2));
        CHECK(caution.value("status") == "caution");
        CHECK(caution.value("canStart").toBool() && caution.value("requiresConfirmation").toBool());
        CHECK(ModelMemory::assess(GiB, ModelMemory::Snapshot()).value("status") == "unknown");
        CHECK(!ModelMemory::assess(GiB, ram(4 * GiB, 0)).value("canStart").toBool());
        CHECK(ModelMemory::assess(0, memory).value("status") == "unknown");
        CHECK(ModelMemory::assess(std::numeric_limits<qint64>::max(), memory).value("status") == "unknown");
        const auto estimate = [&](qint64 size, int context) {
            return ModelMemory::assess(size, memory, context).value("estimatedBytes").toString().toLongLong();
        };
        CHECK(estimate(GiB, 512) < estimate(GiB, 2048));
        CHECK(estimate(GiB, 2048) < estimate(GiB, 4096));
        CHECK(estimate(GiB / 2, 2048) < estimate(GiB, 2048));
        CHECK(ModelMemory::assess(1, memory, 0).value("status") == "unknown");

        QTemporaryDir directory;
        CHECK(directory.isValid());
        const QString path = directory.path() + "/test.gguf";
        QFile model(path);
        CHECK(model.open(QIODevice::WriteOnly));
        model.write("GGUF test");
        model.close();
        TestRuntime runtime(app.applicationFilePath());
        runtime.memory = ram(4 * GiB, 128 * 1024 * 1024);
        CHECK(!runtime.start("low-ram", path));
        CHECK(runtime.state() == "error" && runtime.processId() == 0);
        CHECK(!runtime.errorText().isEmpty());
        runtime.memory = ModelMemory::Snapshot();
        CHECK(!runtime.start("unknown-ram", path) && runtime.processId() == 0);
        runtime.memory = memory;
        CHECK(runtime.start("fits", path));
        wait([&]() { return runtime.processId() > 0; });
        runtime.stop();
        wait([&]() { return runtime.state() == "stopped"; });
        CHECK(runtime.processId() == 0);
        qInfo() << "PASS memory: detection, unknown/zero RAM, reserve, 24 GiB model, context, quantized file size, download risk levels, runtime gate";
        qInfo() << "device probe:" << ModelMemory::deviceSummary(ModelMemory::systemMemory());
        return 0;
    } catch (const std::exception &error) {
        qCritical() << error.what();
        return 1;
    }
}
