const test = require('node:test');
const assert = require('node:assert/strict');
const markdown = require('../../qml/features/chat/Markdown.js');

test('preserves indentation and long lines in fenced code', () => {
    const blocks = markdown.splitBlocks('Intro\n\n~~~python\ndef f():\n    return 123456789\n~~~\n\nEnd');
    assert.deepEqual(blocks, [
        { kind: 'text', text: 'Intro' },
        { kind: 'code', text: 'def f():\n    return 123456789' },
        { kind: 'text', text: 'End' }
    ]);
});

test('keeps unfinished and nested fences while streaming', () => {
    assert.deepEqual(markdown.splitBlocks('~~~\n  x < y'), [{ kind: 'code', text: '  x < y' }]);
    const tick = String.fromCharCode(96);
    assert.deepEqual(markdown.splitBlocks(tick.repeat(4) + '\n' + tick.repeat(3) + '\n' + tick.repeat(4)),
        [{ kind: 'code', text: tick.repeat(3) }]);
});
