# Проверки проекта

`unit/` — проверки чистой логики и структуры проекта на встроенном тестовом раннере Node.js.
`qml/` — проверки QML-адаптера и палитры через QtTest, без Sailfish Silica.

## Логика и структура

```sh
node --test tests/unit/mock-state.test.cjs tests/unit/project-structure.test.cjs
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
Проверка настоящей stories260K обязательна для этого раннера: переменная `GGUF_TEST_MODEL`
должна указывать на модель с SHA-256 из [core/runtime/README](../core/runtime/README.md).

Ручной прогон нового RPM: пустой реальный список → импорт через FilePickerPage → успех →
повтор того же содержимого → ошибка дубликата; неверный файл → ошибка заголовка;
большой файл → прогресс → отмена без `.part` и новой записи; перезапуск → прежний список.
Для реального файла не должны появляться демо-ответы или успешный запуск движка.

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
в Aurora OS. Тесты моков не подтверждают работу настоящего llama-server, загрузок или IPC.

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
