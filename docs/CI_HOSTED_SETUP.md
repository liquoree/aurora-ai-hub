# Проверки GitHub Actions

| Workflow | Запуск | Назначение |
| --- | --- | --- |
| `pr-docs.yml` | PR в main | Требует STATUS или объяснённое исключение для функциональных изменений |
| `aurora-ci.yml` | PR в main, вручную | Полный RPM x86_64 через Aurora Build Tools; включает сборку runtime |
| `aurora-hosted-probe.yml` | PR в main | Диагностика Docker, сети и ресурсов |
| `local-checks.yml` | PR в main, вручную | Node, C++/SQLite/HTTP с тестовым сервером, QML на Qt 5 Ubuntu |
| `llama-server.yml` | Прежняя ветка Issue #9, вручную | Отдельный закреплённый CPU-бинарник |
| `llama-server-mb2.yml` | Изменение workflow в прежней ветке Issue #9 | Standalone-сборка MB2 |
| `llama-server-emulator.yml` | Изменение workflow в прежней ветке Issue #9 | Прежний эксперимент с x86_64 эмулятором |

Файлы находятся в `.github/workflows/`. Последние три сохраняют отдельные исследования движка:
их branch-фильтры не означают автоматический запуск на каждом PR в main.
Текущая упаковка runtime описана в [LOCAL_CHAT](LOCAL_CHAT.md).

## Границы

`aurora-ci.yml` использует `hub.omp.ru/public/sdk-build-tools:5.2.1` и `apptool build --x64`.
Для внешних fork-PR сборка RPM пропускается. Первая сборка runtime требует загрузки закреплённого
архива. Проверять доступность реестра, codeload.github.com, ресурсы и результат самого job.

Новый `local-checks.yml` загружает маленькую stories260K по закреплённому URL и SHA-256.
Он собирает `tests/CMakeLists.txt` без Sailfish Silica. Тестовый HTTP-сервер — часть раннера,
а настоящий инференс запускается только при явном `GGUF_TEST_SERVER` и в этом job не заявлен.
Host Qt 5 Ubuntu не заменяет Qt 5.6.3 целевого SDK, Sailjail или ARM-прогон.

Новый workflow локально подготовлен, но его удалённый запуск до commit/push не подтверждён.
Наличие YAML, RPM или исторического зелёного job не означает, что новая версия проверена.

## Документация PR

Изменения src/core/qml/CMake требуют обновления `docs/STATUS.md` либо обоснованного исключения
«Документация статуса: не требуется». Этот барьер не проверяет достоверность описания.
В текущей работе STATUS обновлён; фактические результаты — [VALIDATION](VALIDATION.md).

Перед публикацией повторить [tests/README](../tests/README.md), проверить diff и новые файлы.
Агент не выполняет commit/push и не меняет настройки репозитория без разрешения.
