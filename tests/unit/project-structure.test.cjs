// проверяем пути с точным регистром, чтобы переносы не ломали linux и aurora os.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const root = path.resolve(__dirname, '../..');
const qmlRoot = path.join(root, 'qml');
const cmake = fs.readFileSync(path.join(root, 'CMakeLists.txt'), 'utf8');
const project = cmake.match(/project\(([^\s)]+)/)[1];
const shortName = cmake.match(/set\(short_name\s+([^\s)]+)/)[1];

function walk(directory) {
    return fs.readdirSync(directory, { withFileTypes: true }).flatMap(entry => {
        const fullPath = path.join(directory, entry.name);
        return entry.isDirectory() ? walk(fullPath) : [fullPath];
    });
}

function exactPath(target) {
    const relative = path.relative(root, target);
    assert.ok(!relative.startsWith('..') && !path.isAbsolute(relative), `Путь вне проекта: ${target}`);
    let current = root;
    for (const segment of relative.split(path.sep).filter(Boolean)) {
        assert.ok(fs.readdirSync(current).includes(segment), `Путь или регистр неверен: ${relative}`);
        current = path.join(current, segment);
    }
    return current;
}

function expand(file) {
    return file.replace('${short_name}', shortName).replace('${PROJECT_NAME}', project);
}

test('локальные импорты и переходы QML существуют с точным регистром', () => {
    for (const file of walk(qmlRoot).filter(file => file.endsWith('.qml'))) {
        const source = fs.readFileSync(file, 'utf8');
        const patterns = [/^\s*import\s+"([^"]+)"/gm, /Qt\.resolvedUrl\("([^"]+)"\)/g];
        for (const pattern of patterns) {
            for (const match of source.matchAll(pattern)) {
                const target = exactPath(path.resolve(path.dirname(file), match[1]));
                assert.ok(fs.existsSync(target), `${file}: ${match[1]}`);
            }
        }
    }
});

test('CMake перечисляет существующие исходники и все устанавливаемые QML-компоненты', () => {
    const block = cmake.match(/set\(SOURCES\s+([\s\S]*?)\n\)/);
    assert.ok(block, 'Отсутствует явный список SOURCES');
    const sources = block[1].split(/\r?\n/).map(line => line.trim()).filter(Boolean).map(expand);
    assert.equal(new Set(sources).size, sources.length, 'Повтор исходника в CMake');
    for (const source of sources) {
        assert.ok(fs.statSync(exactPath(path.join(root, source))).isFile(), `Не файл: ${source}`);
    }
    const runtimeFiles = walk(qmlRoot).filter(file => /\.(qml|js)$/.test(file) || path.basename(file) === 'qmldir');
    for (const file of runtimeFiles) {
        const relative = path.relative(root, file).split(path.sep).join('/');
        assert.ok(sources.includes(relative), `QML-ресурс не добавлен в CMake: ${relative}`);
    }
    assert.ok(cmake.includes('install(DIRECTORY qml'), 'Каталог QML должен устанавливаться целиком');
    assert.ok(cmake.includes('PATTERN "qmldir"'), 'Описание singleton должно попадать в пакет');
});

test('пути дополнительных ресурсов и системных иконок сборки корректны', () => {
    const block = cmake.match(/add_custom_target\(distfiles\s+SOURCES\s+([\s\S]*?)\)/);
    assert.ok(block, 'Отсутствует список дополнительных ресурсов');
    const entries = block[1].split(/\r?\n/).map(line => line.trim()).filter(Boolean);
    for (const entry of entries.filter(entry => entry !== '${TsFiles}' && entry !== '${IconFiles}')) {
        assert.ok(fs.statSync(exactPath(path.join(root, expand(entry)))).isFile());
    }
    const sizes = cmake.match(/set\(IconSize\s+([^)]*)\)/)[1].trim().split(/\s+/);
    for (const size of sizes) {
        exactPath(path.join(root, 'icons', size, `${project}.png`));
    }
});

test('«Суть» QML imports resolve to the shared source components', () => {
    const appRoot = path.join(root, 'apps/sut/qml');
    const files = walk(appRoot).filter(file => file.endsWith('.qml'));
    assert.ok(files.length > 0, 'Нет QML-экрана приложения «Суть»');
    for (const file of files) {
        const source = fs.readFileSync(file, 'utf8');
        for (const match of source.matchAll(/^\s*import\s+"([^"]+)"/gm)) {
            const requested = match[1];
            const target = requested.startsWith('shared/')
                ? path.join(qmlRoot, requested)
                : path.resolve(path.dirname(file), requested);
            assert.ok(fs.existsSync(target), `${file}: отсутствует импорт ${requested}`);
        }
    }
    const appCmake = fs.readFileSync(path.join(root, 'apps/sut/CMakeLists.txt'), 'utf8');
    for (const file of ['qml/sut.qml', 'shared/style/AppStyle.qml',
                        'shared/style/qmldir', 'shared/components/ActionButton.qml',
                        'shared/components/AppPage.qml', 'shared/components/ScreenHeader.qml',
                        'shared/components/Surface.qml']) {
        assert.ok(appCmake.includes(file.split('/').slice(-2).join('/'))
            || appCmake.includes(file.split('/').slice(-1)[0]), `Проверь установку общего ресурса ${file}`);
    }
});

test('«Суть» starts as a Silica ApplicationWindow with an initial page', () => {
    const ui = fs.readFileSync(path.join(root, 'apps/sut/qml/sut.qml'), 'utf8');
    assert.match(ui, /ApplicationWindow\s*\{\s*initialPage/);
    assert.match(ui, /initialPage\s*:\s*Component\s*\{/);
    assert.match(ui, /Shared\.AppPage\s*\{/);
});

test('архивное приложение AI Notes не объявлено целями текущей сборки', () => {
    const sutCmake = fs.readFileSync(path.join(root, 'apps/sut/CMakeLists.txt'), 'utf8');
    const spec = fs.readFileSync(path.join(root, 'rpm/ru.auroraaihub.aurora_ai_hub.spec'), 'utf8');
    assert.doesNotMatch(cmake, /ru\.auroraaihub\.smart_notes|examples\/smart-notes/i);
    assert.doesNotMatch(sutCmake, /smart_notes|smart-notes/i);
    assert.doesNotMatch(spec, /%package\s+-n\s+ru\.auroraaihub\.smart_notes/i);
});
test('каталог показывает уже установленный GGUF и блокирует повторную загрузку', () => {
    const catalog = fs.readFileSync(path.join(root, 'core/models/HuggingFaceCatalog.cpp'), 'utf8');
    const ui = fs.readFileSync(path.join(root, 'qml/features/catalog/CatalogModelPage.qml'), 'utf8');
    assert.match(catalog, /refreshInstalledFiles/);
    assert.match(catalog, /Эта модель уже есть на устройстве/);
    assert.match(ui, /На устройстве/);
    assert.match(ui, /!modelData\.installed/);
});

test('из страницы модели доступно явное удаление', () => {
    const ui = fs.readFileSync(path.join(root, 'qml/features/models/ModelPage.qml'), 'utf8');
    const hub = fs.readFileSync(path.join(root, 'qml/features/models/ModelHub.qml'), 'utf8');
    const session = fs.readFileSync(path.join(root, 'core/chat/ChatSession.h'), 'utf8');
    assert.match(ui, /Удалить модель и её чаты/);
    assert.match(ui, /function requestRemove/);
    assert.match(ui, /icon\.source: \"image:\/\/theme\/icon-m-delete\"/);
    assert.match(ui, /function requestRemoveChat/);
    assert.match(hub, /function removeChat/);
    assert.match(session, /Q_INVOKABLE bool removeChat/);
});

test('приложения используют разные исходники иконок', () => {
    for (const file of ['icons/aurora-ai-hub.svg', 'icons/sut.svg'])
        assert.ok(fs.existsSync(path.join(root, file)), 'Нет векторного исходника ' + file);
    for (const size of ['86x86', '108x108', '128x128', '172x172']) {
        for (const name of ['ru.auroraaihub.aurora_ai_hub', 'ru.auroraaihub.sut']) {
            const png = path.join(root, 'icons', size, name + '.png');
            assert.ok(fs.existsSync(png), 'Нет иконки ' + png);
            const bytes = fs.readFileSync(png);
            assert.equal(bytes.readUInt32BE(16), Number(size.split('x')[0]));
            assert.equal(bytes.readUInt32BE(20), Number(size.split('x')[1]));
        }
    }
});
test('инструкция суммаризации задаёт сжатие с сохранением ключевого смысла', () => {
    const service = fs.readFileSync(path.join(root, 'core/integrations/intents/SummarizeIntentService.cpp'), 'utf8');
    for (const requirement of ['основной тезис', 'важную подтему', 'причинно-следственные связи',
        'Само наличие даты или числа не делает деталь важной', 'примерно к трети исходного объёма',
        'не показывай', 'анализ']) {
        assert.ok(service.includes(requirement), 'Нет требования промпта: ' + requirement);
    }
});

test('«Суть» and Aurora AI Hub agree on the cancellable intent contract', () => {
    const contract = fs.readFileSync(path.join(root, 'core/integrations/intents/SummarizeContract.h'), 'utf8');
    const service = fs.readFileSync(path.join(root, 'core/integrations/intents/SummarizeIntentService.cpp'), 'utf8');
    const client = fs.readFileSync(path.join(root, 'apps/sut/src/SummarizeController.cpp'), 'utf8');
    const ui = fs.readFileSync(path.join(root, 'apps/sut/qml/sut.qml'), 'utf8');
    const hostDesktop = fs.readFileSync(path.join(root, 'ru.auroraaihub.aurora_ai_hub.desktop'), 'utf8');
    const clientDesktop = fs.readFileSync(path.join(root, 'apps/sut/ru.auroraaihub.sut.desktop'), 'utf8');
    const rpm = fs.readFileSync(path.join(root, 'rpm/ru.auroraaihub.aurora_ai_hub.spec'), 'utf8');
    const appCmake = fs.readFileSync(path.join(root, 'apps/sut/CMakeLists.txt'), 'utf8');
    assert.ok(contract.includes('X-AuroraAIHub-Summarize'));
    assert.ok(contract.includes('X-AuroraAIHub-CancelSummarize'));
    assert.ok(service.includes('SummarizeContract::kSummarizeIntent'));
    assert.ok(service.includes('SummarizeContract::kCancelIntent'));
    assert.ok(client.includes('SummarizeContract::kSummarizeIntent'));
    assert.ok(client.includes('SummarizeContract::kCancelIntent'));
    for (const status of ['complete', 'failed', 'cancelled']) {
        assert.ok(service.includes(`QStringLiteral("${status}")`));
    }
    assert.ok(service.includes('kMaximumInputLength'));
    assert.ok(service.includes('m_client.cancel()'));
    assert.ok(client.includes('kRequestTimeoutMs'));
    assert.ok(client.includes('onlyPreferred'));
    assert.ok(ui.includes('summarizer.cancel()'));
    assert.ok(ui.includes('summarizer.copyText'));
    assert.ok(hostDesktop.includes(
        'Intents=X-AuroraAIHub-Summarize;X-AuroraAIHub-CancelSummarize'));
    assert.ok(service.includes('SummarizeContract::kProgressIntent'));
    assert.ok(client.includes('SummarizeContract::kProgressIntent'));
    assert.ok(fs.readFileSync(path.join(root, 'apps/sut/ru.auroraaihub.sut.desktop'), 'utf8')
        .includes('Intents=X-AuroraAIHub-SummaryProgress'));
    assert.ok(clientDesktop.includes('OrganizationName=ru.auroraaihub'));
    assert.ok(rpm.includes('%package -n ru.auroraaihub.sut'));
    assert.ok(!rpm.includes('Requires:   %{name} = %{version}-%{release}'));
    assert.ok(rpm.includes('%package -n ru.auroraaihub.sut'));
    assert.ok(rpm.includes('%define __requires_exclude ^libruntime-manager-qt5.*$'));
    assert.match(appCmake, /foreach\(_size 86x86 108x108 128x128 172x172\)/);
    assert.match(appCmake, /icons\/\$\{_size\}\/\$\{SUT_NAME\}\.png/);
    for (const size of ['86x86', '108x108', '128x128', '172x172']) {
        assert.ok(rpm.includes('hicolor/' + size + '/apps/ru.auroraaihub.sut.png'));
    }
});
test('каталоги переводов не ссылаются на удалённые страницы', () => {
    for (const file of walk(path.join(root, 'translations')).filter(file => file.endsWith('.ts'))) {
        const source = fs.readFileSync(file, 'utf8');
        for (const match of source.matchAll(/<location\s+filename="([^"]+)"/g)) {
            exactPath(path.resolve(path.dirname(file), match[1]));
        }
    }
});
