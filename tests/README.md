# Проверки проекта

`unit/` — проверки Node.js и C++-раннеры ModelManager, локального чата и AiClient.
`qml/` — проверки QML-адаптера и палитры через QtTest, без Sailfish Silica.

## Логика и структура

```sh
node --test tests/unit/*.test.cjs
```

Проверка структуры проверяет существование и регистр локальных импортов и URL переходов,
полноту списка исходников CMake, пути ресурсов сборки и файлов в каталогах переводов.
Запускать после добавления, удаления или переноса файлов.

## QtTest

```sh
qmltestrunner -input tests/qml -platform offscreen
```

Нужны Qt 5, QtQuick и QtTest. Для headless-проверки может понадобиться `QT_QUICK_BACKEND=software`.
В Windows Aurora SDK инструменты доступны в `C:/AuroraOS/bin/qmllive/`.

## Проверки ModelManager на Qt 5.6.3

`modelmanager_check` использует только Qt Core и собирается опционально с
`-DBUILD_MODEL_TESTS=ON`; приложение не получает тестовых режимов запуска или новых библиотек.
На установленном Windows SDK проверено так (имя контейнера и пути сверять с Docker mounts):

```powershell
$engine = 'aurora-os-build-engine-5.2.1.200-mb2_Lenovo'
$repo = '/c/Users/Lenovo/Projects/aurora-ai-hub'
docker exec --user mersdk --workdir "$repo/build/gguf-import-rpm" $engine `
    mb2 --target AuroraOS-5.2.1.200-x86_64 build-shell `
    cmake -S $repo -B "$repo/build/gguf-import-checks" -GNinja -DBUILD_MODEL_TESTS=ON
docker exec --user mersdk --workdir "$repo/build/gguf-import-rpm" $engine `
    mb2 --target AuroraOS-5.2.1.200-x86_64 build-shell `
    ninja -C "$repo/build/gguf-import-checks" modelmanager_check
```

Передать `modelmanager_check` и `stories260K.gguf` в отдельную папку эмулятора через SCP
с ключом и SSH-портом из `sfdk device list`, затем выставить тестовому бинарнику `chmod u+x`.
Эмулятор не должен запускать Windows-исполняемые файлы. В проверенном окружении ключ SDK —
`C:/AuroraOS/vmshare/ssh/private_keys/sdk`, порт — 2223, пользователь — `defaultuser`.

```powershell
& C:/AuroraOS/bin/sfdk.exe --no-session emulator exec AuroraOS-5.2.1.200 -- `
    env QT_LOGGING_TO_CONSOLE=1 `
    GGUF_TEST_MODEL=/home/defaultuser/Downloads/aurora-ai-hub-tests/stories260K.gguf `
    /home/defaultuser/Downloads/aurora-ai-hub-tests/modelmanager_check
```

Тесты работают в QTemporaryDir и не меняют пользовательский список. Нехватка места
моделируется переопределением `availableBytes()`, сбой индекса — препятствием записи;
это не проверка физического заполнения файловой системы. Отдельно проверяются
очистка после аварийного выхода дочернего процесса и повторный импорт отсутствующего файла.
Аварийный тест не требует обязательного `.part`: Qt на Linux может открыть безымянный
QTemporaryFile, который исчезает при завершении процесса. Для именованного остатка проверяются
его формат и очистка; отдельная фикстура `import-stale.part` гарантирует проверку очистки
независимо от файловой системы. После аварии не должно быть готовой модели или индекса,
а повторный импорт должен завершаться успешно.
На Linux режим безымянных файлов можно дополнительно проверить, запустив раннер с
`TMPDIR=/dev/shm` (если tmpfs доступна и в ней достаточно места).
Проверка настоящей stories260K обязательна для этого раннера: переменная `GGUF_TEST_MODEL`
должна указывать на модель с SHA-256 из [core/runtime/README](../core/runtime/README.md).

Ручной прогон нового RPM: пустой реальный список → импорт через FilePickerPage → успех →
повтор того же содержимого → ошибка дубликата; неверный файл → ошибка заголовка;
большой файл → прогресс → отмена без `.part` и новой записи; перезапуск → прежний список.
Для реального файла не должны появляться демо-ответы. В текущей интеграции запуск движка
и настоящий ответ проверяются отдельно по сценарию ниже.

## Локальный runtime и история

Общий контракт и параметры сборки — [LOCAL_CHAT](../docs/LOCAL_CHAT.md).
Дополнительный раннер `local_chat_check` использует только Qt Core/Network/Sql.
Собирается из корневого проекта с `BUILD_LOCAL_CHAT_TESTS=ON` либо независимо от Silica:

```sh
cmake -S tests -B build/core-checks -GNinja
cmake --build build/core-checks --parallel 2
cd build/core-checks
GGUF_TEST_MODEL=/absolute/path/stories260K.gguf ctest --output-on-failure
```

Запускать внутри целевого SDK или на Linux с Qt 5 и SQLite-драйвером.
В SDK CMake 3.19 запускать ctest из каталога сборки: `--test-dir` им не поддерживается.
ModelManager требует настоящую stories260K с закреплённым SHA-256; модель не добавляется в Git.

Без `GGUF_TEST_SERVER` раннер проверяет SQLite, параметризованные значения, восстановление
незавершённого ответа, изоляцию контекста, системный промпт и сохранение старых пар при обрезке контекста,
тестовый дочерний процесс, фрагментированный UTF-8 SSE,
отмену в потоке, HTTP-ошибку, длинный запрос, отсутствие бинарника и аварию процесса.
На Linux проверяется гибель сервера после аварийного выхода родителя без деструкторов.
Для настоящего инференса дополнительно задать `GGUF_TEST_SERVER=/absolute/path/llama-server`.
Отсутствие этой переменной печатает SKIP, а не подтверждение реального ответа.

Дополнительные QA-сценарии проверяют блокировки обоих хранилищ, отказ записи в SQLite
неподдерживаемой версии, повреждённую базу, откат транзакции, лимиты и сохранение черновиков,
отмену до запуска runtime и повтор, запрет запуска изменённого GGUF, смену модели и удаление
только её истории. Для ModelManager также проверяются отмена SHA-256, восстановление метаданных
и резервной копии индекса, сохранность неверных файлов, GGUF v2 и путь с Unicode/пробелами.
Настройки системного промпта проверяются отдельно: обрезка пробелов, граница 4000 символов,
отказ для 4001 без изменения прежнего значения, сохранение пустой строки и изоляция истории.
Каждый сценарий получает чистые QSettings в тестовом каталоге.

`aiclient_check` использует локальный HTTP-сервер в процессе теста. Проверяет 11 вариантов
ошибок JSON/HTTP/SSE и повтор после каждого, ограничения размера ответа, сохранение системного
промпта при удалении старой пары, предельный размер последнего запроса, обычное продолжение
текста без шаблона, многострочный SSE, `[DONE]`, отмену и поздний ответ старого запроса.
Пять вариантов параметров проверяют `n_predict` и `temperature` в отправленном JSON.
GGUF и настоящий runtime этому раннеру не нужны. Он входит в независимую сборку `tests/`,
но не добавляется в обычный RPM. Таймауты CTest: ModelManager 180 с, чат 420 с, AiClient 120 с.

### Проверка памяти тестируемого C++

Отдельная сборка на Linux с GCC/Clang, Qt 5 и SQLite:

```sh
cmake -S tests -B build/core-sanitizers -GNinja -DCMAKE_BUILD_TYPE=Debug -DQA_ENABLE_SANITIZERS=ON
cmake --build build/core-sanitizers --parallel 2
cd build/core-sanitizers
GGUF_TEST_MODEL=/absolute/path/stories260K.gguf \
  ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --output-on-failure
```

Опция включает AddressSanitizer/UBSan только у тестовых исполняемых файлов и собранного в них
кода `core/`. Она не меняет флаги RPM, не инструментирует системный Qt и отдельный llama-server
и не измеряет потребление RAM моделями. По умолчанию выключена.

### Автоматизация

`aurora-ci.yml` запускает Node.js 22, два C++-прогона (обычный и санитайзеры), QML,
а затем RPM x86_64 при успехе проверок. Журналы и JUnit-отчёты C++/QML сохраняются
как артефакты на 14 дней; ошибка теста не скрывается командой `tee` благодаря `bash -o pipefail`.
Подробности и границы CD — [CI_HOSTED_SETUP](../docs/CI_HOSTED_SETUP.md).

На базе `cb1c202` реальный smoke с stories260K и стандартным системным промптом не проходит:
647 токенов подготовленного запроса при бюджете 88. В обычном CI `GGUF_TEST_SERVER` не задан;
там проверяются импорт настоящего файла и протокол с тестовым сервером, а инференс явно SKIP.
Продуктовый промпт не сокращался ради фикстуры. Это ограничение smoke-набора;
оно не подтверждает и не опровергает работу chat/instruct-моделей Llama/Qwen.

При запуске вне build-shell на устройстве нужной архитектуры передать оба раннера и модель
в отдельный тестовый каталог, задать `QT_LOGGING_TO_CONSOLE=1`. Раннеры используют QTemporaryDir,
не изменяют пользовательскую базу. В настоящем UI отдельно проверить:

1. Импорт → карточка → запуск без чата → готовность → чат → настоящий ответ.
2. Остановку ответа, перезапуск, сохранённый диалог и независимость двух чатов.
3. Клавиатуру и кнопку справа, длинные тексты, обе темы и ориентации.
4. Остановку приложения с работающей моделью и отсутствие оставшегося сервера.

Проверять rpmlint и regular-профиль `rpm-validator`. Подписанный пакет устанавливать через
SDK/APM (`sdk-deploy-rpm --silent --keepUserData`), с сохранением данных. Системные запросы
разрешений подтверждает пользователь; политики безопасности для теста не отключать.

## Сборка Aurora SDK и устаревшие пути CMake

После переключения ветки или переноса QML повторно сконфигурировать CMake в Aurora IDE.
Если ошибка всё ещё ссылается на удалённый `qml/modules/.../AboutPage.qml`, проверить корень
открытого проекта и каталог сборки. Текущие исходники лежат в `qml/features/`; возвращать
удалённую страницу ради старого кеша не нужно. При необходимости выбрать новый каталог
внутри `build/`, затем выполнить конфигурацию и сборку выбранного комплекта Aurora OS.

2026-12-01 сборка проверена через Docker Build Engine установленного Windows SDK.
Пример PowerShell для этого окружения; имя контейнера и пути зависят от установки:

```powershell
$engine = 'aurora-os-build-engine-5.2.1.200-mb2_liquoree'
$docker = 'C:\Program Files\Docker\Docker\resources\bin\docker.exe'
$repoInEngine = '/c/Users/liquoree/aurora-ai-hub'
$buildInEngine = "$repoInEngine/build/fix-cmake-paths"
New-Item -ItemType Directory -Force 'C:\Users\liquoree\aurora-ai-hub\build\fix-cmake-paths'
& $docker exec --user mersdk --workdir $buildInEngine $engine `
    mb2 --target AuroraOS-5.2.1.200-x86_64 `
    --no-fix-version --no-pull-build-requires build --enable-debug $repoInEngine
```

Build Engine должен быть запущен, зависимости комплекта — уже установлены.
Пути внутри контейнера сверять с его bind mounts, имя — с `docker ps`.
`--no-fix-version` отключает автоматическую правку версии, `--no-pull-build-requires` —
установку зависимостей. `--enable-debug` включает стандартные debuginfo/debugsource RPM;
без него MB2 отключает debug-пакеты и rpmlint может сообщать `unstripped-binary-or-object`.
Основной RPM появится в `RPMS/` выбранного каталога сборки. Проверить итог rpmlint отдельно:
MB2 может вернуть успех даже при ошибках линтера из-за `TreatErrorsAsWarnings`.

В spec явно сохраняется changelog (`_changelog_trimage 0`): значение `-1` в установленном
SDK удаляло все записи и вызывало `no-changelogname-tag` даже при наличии `%changelog`.
Успешная сборка не подтверждает установку, нативную отрисовку или реальный инференс.

## Что эти проверки не подтверждают

`qmllint` дополнительно проверяет синтаксис QML/JS, но не заменяет запуск с нативными компонентами.
Сборку RPM, разрешения, нативную отрисовку, навигацию и экранную клавиатуру проверять отдельно
в Aurora OS. Тесты моков не подтверждают инференс. Реальный C++-прогон требует
`GGUF_TEST_SERVER`; онлайн-загрузки и будущий внешний API этими тестами не проверяются.

## Перед собственным commit/push

```sh
git status --short
git diff --check
git diff --cached --check
```

Сверить не только индекс, но и новые файлы. Перед своим коммитом выполнить `git add -A`
из корня репозитория и проверить `git diff --cached --stat`: новые QML, тесты и документы
должны попасть в коммит вместе с удалением прежних путей. Игнорируемые build, `*.user`,
GGUF и локальные секреты не добавлять принудительно. Агент не выполняет commit/push без разрешения.

Проверки GitHub Actions выполнятся после публикации, их локальная проверка не заменяет.
Результат текущей работы и ограничения — [STATUS](../docs/STATUS.md),
порядок чтения — [AGENTS](../AGENTS.md), условия CI — [CI_HOSTED_SETUP](../docs/CI_HOSTED_SETUP.md).

## Сравнительный замер скорости llama-server

Скрипт `tests/performance/bench-llama.sh` принимает базовый и тестовый ELF, GGUF-файл,
число потоков и количество повторов. Он запускает серверы по очереди на одном порту,
делает отдельный прогрев и считает медиану ответов `/completion` с отключённым кешем промпта.
Пример внутри эмулятора:

```sh
chmod +x bench-llama.sh llama-server-base llama-server-test
./bench-llama.sh ./llama-server-base ./llama-server-test ./Qwen2.5-0.5B-Instruct-Q4_K_M.gguf 4 5
```

Сравнивайте на одной модели и с одинаковым контекстом/лимитом токенов. Тест использует
`-c 2048`, `-t` из аргумента, `-ngl 0`, `n_predict=32`, `temperature=0` и `cache_prompt=false`.
Время старта и загрузки модели в замер генерации не входит. Скрипт удаляет только собственный
временный каталог `/tmp/aurora-llama-bench.*`.
