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

test('каталоги переводов не ссылаются на удалённые страницы', () => {
    for (const file of walk(path.join(root, 'translations')).filter(file => file.endsWith('.ts'))) {
        const source = fs.readFileSync(file, 'utf8');
        for (const match of source.matchAll(/<location\s+filename="([^"]+)"/g)) {
            exactPath(path.resolve(path.dirname(file), match[1]));
        }
    }
});
