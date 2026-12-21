// проверки независимости чатов и переходов мокового адаптера; запускать через node --test.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const source = path.join(__dirname, '../../qml/mocks/MockState.js');
const sandbox = {};
vm.createContext(sandbox);
vm.runInContext(fs.readFileSync(source, 'utf8'), sandbox);
const plain = value => JSON.parse(JSON.stringify(value));
const step = (state, type, fields = {}) => sandbox.dispatch(state, { type, now: 100, ...fields });
const light = 'demo-light';

test('сортировка закреплённых, поиск и отдельный каталог', () => {
    const state = sandbox.initialState();
    assert.equal(sandbox.modelList(state, true, '').length, 2);
    assert.equal(sandbox.modelList(state, false, '').length, 3);
    assert.equal(sandbox.modelList(state, true, '')[0].id, light);
    assert.equal(sandbox.modelList(state, false, 'СОКРАЩЕНИЕ')[0].id, 'demo-editor');
    assert.equal(sandbox.modelList(state, true, 'нет такой модели').length, 0);
});

test('загрузка, отмена, ошибка и повтор не создают дубликаты', () => {
    const id = 'demo-editor';
    let state = sandbox.initialState();
    state = step(state, 'install', { modelId: id });
    state = step(state, 'tick');
    assert.equal(sandbox.findModel(state, id).download, 10);
    state = step(state, 'cancelInstall', { modelId: id });
    assert.equal(sandbox.findModel(state, id).installed, false);
    state = step(state, 'failDownload');
    state = step(state, 'install', { modelId: id });
    state = step(state, 'tick');
    assert.ok(sandbox.findModel(state, id).error);
    state = step(state, 'install', { modelId: id });
    for (let i = 0; i < 10; i++) state = step(state, 'tick');
    assert.equal(sandbox.findModel(state, id).installed, true);
    assert.equal(state.models.length, 3);
});

test('успешный запуск автоматически подключает модель к экосистеме без чата', () => {
    const original = sandbox.initialState();
    let state = step(original, 'start', { modelId: light });
    assert.equal(sandbox.findModel(original, light).runtime, 'stopped');
    assert.equal(sandbox.findModel(state, light).runtime, 'starting');
    assert.equal(state.activeModelId, '');
    state = step(state, 'tick');
    assert.equal(state.activeModelId, light);
    assert.equal(state.chats.length, 0);
    state = step(state, 'stop', { modelId: light });
    assert.equal(state.activeModelId, '');
});

test('чаты изолированы, привязка модели неизменна, черновик восстанавливается', () => {
    let state = sandbox.initialState();
    state = step(state, 'createChat', { modelId: light });
    state = step(state, 'createChat', { modelId: light });
    state = step(state, 'createChat', { modelId: 'demo-helper' });
    state = step(state, 'draft', { chatId: 'chat-2', text: 'черновик' });
    state = step(state, 'send', { chatId: 'chat-1', text: 'первый вопрос' });
    for (let i = 0; i < 40; i++) state = step(state, 'tick');
    assert.equal(sandbox.findChat(state, 'chat-1').messages.length, 2);
    assert.equal(sandbox.findChat(state, 'chat-2').messages.length, 0);
    assert.equal(sandbox.findChat(state, 'chat-2').draft, 'черновик');
    assert.equal(sandbox.chatList(state, light).length, 2);
    assert.equal(sandbox.chatList(state, 'demo-helper').length, 1);
    assert.deepEqual(plain(sandbox.contextMessages(state, 'chat-2')), []);
    assert.equal(sandbox.contextMessages(state, 'chat-1').length, 2);
    assert.equal(sandbox.findChat(state, 'chat-1').modelId, light);
    assert.throws(() => step(state, 'send', {
        chatId: 'chat-1', modelId: 'demo-helper', text: 'смена модели'
    }));
});

test('пустое сообщение отклоняется, запуск и отправка создают один запрос', () => {
    let state = step(sandbox.initialState(), 'createChat', { modelId: light });
    assert.throws(() => step(state, 'send', { chatId: 'chat-1', text: '   ' }));
    state = step(state, 'send', { chatId: 'chat-1', text: 'текст' });
    assert.equal(sandbox.findModel(state, light).runtime, 'starting');
    assert.equal(state.chats[0].messages.length, 2);
    assert.throws(() => step(state, 'send', { chatId: 'chat-1', text: 'дубль' }));
    state = step(state, 'tick');
    assert.ok(state.chats[0].messages[1].text.length > 0);
    assert.equal(state.activeModelId, light);
});

test('отмена и остановка модели сохраняют историю и исключают неполный ответ из контекста', () => {
    let state = step(sandbox.initialState(), 'createChat', { modelId: light });
    state = step(state, 'send', { chatId: 'chat-1', text: 'текст' });
    state = step(state, 'tick');
    state = step(state, 'cancelGeneration', { chatId: 'chat-1' });
    assert.equal(state.generation, null);
    assert.equal(state.chats[0].messages[1].status, 'cancelled');
    assert.equal(sandbox.contextMessages(state, 'chat-1').length, 1);
    state = step(state, 'send', { chatId: 'chat-1', text: 'ещё вопрос' });
    state = step(state, 'stop', { modelId: light });
    assert.equal(state.generation, null);
    assert.equal(state.chats[0].messages.length, 4);
});

test('ошибка запуска завершает ожидание ответа и разрешает повтор', () => {
    let state = step(sandbox.initialState(), 'createChat', { modelId: light });
    state = step(state, 'failStart');
    state = step(state, 'send', { chatId: 'chat-1', text: 'текст' });
    state = step(state, 'tick');
    assert.equal(state.generation, null);
    assert.equal(state.chats[0].messages[1].status, 'failed');
    assert.equal(sandbox.findModel(state, light).runtime, 'error');
    state = step(state, 'send', { chatId: 'chat-1', text: 'повтор' });
    state = step(state, 'tick');
    assert.equal(sandbox.findModel(state, light).runtime, 'running');
});

test('удаление модели не затрагивает чужие чаты и позволяет повторную установку', () => {
    let state = step(sandbox.initialState(), 'createChat', { modelId: light });
    state = step(state, 'createChat', { modelId: 'demo-helper' });
    state = step(state, 'send', { chatId: 'chat-1', text: 'текст' });
    state = step(state, 'remove', { modelId: light });
    assert.equal(state.generation, null);
    assert.equal(state.chats.length, 1);
    assert.equal(state.chats[0].modelId, 'demo-helper');
    assert.equal(sandbox.findModel(state, light).installed, false);
    state = step(state, 'install', { modelId: light });
    for (let i = 0; i < 10; i++) state = step(state, 'tick');
    assert.equal(sandbox.findModel(state, light).installed, true);
    assert.equal(state.models.length, 3);
});

test('удаление отдельного чата отменяет его генерацию и сохраняет остальные чаты', () => {
    let state = step(sandbox.initialState(), 'createChat', { modelId: light });
    state = step(state, 'createChat', { modelId: light });
    state = step(state, 'send', { chatId: 'chat-1', text: 'текст' });
    state = step(state, 'removeChat', { chatId: 'chat-1' });
    assert.equal(state.generation, null);
    assert.equal(sandbox.findChat(state, 'chat-1'), null);
    assert.equal(sandbox.findChat(state, 'chat-2').modelId, light);
    assert.equal(state.chats.length, 1);
});

test('сбой нового запуска не меняет активный сервис, успешный повтор выбирает новую модель', () => {
    let state = step(sandbox.initialState(), 'start', { modelId: light });
    state = step(state, 'tick');
    state = step(state, 'failStart');
    state = step(state, 'start', { modelId: 'demo-helper' });
    assert.equal(state.activeModelId, light);
    state = step(state, 'tick');
    assert.equal(sandbox.findModel(state, 'demo-helper').runtime, 'error');
    assert.equal(state.activeModelId, light);
    state = step(state, 'start', { modelId: 'demo-helper' });
    state = step(state, 'tick');
    assert.equal(state.activeModelId, 'demo-helper');
    state = step(state, 'stop', { modelId: light });
    assert.equal(state.activeModelId, 'demo-helper');
});
