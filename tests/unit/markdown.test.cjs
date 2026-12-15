const test = require('node:test');
const assert = require('node:assert/strict');
const markdown = require('../../qml/features/chat/Markdown.js');
const colors = { code: '#242424', link: '#bbbbff', quote: '#cccccc' };
const render = text => markdown.render(text, colors);

test('renders headings, emphasis, lists and quotes', () => {
    const html = render('# Заголовок\n\n**Жирный** и *курсив*\n\n- Один\n- Два\n\n> Цитата');
    for (const fragment of ['Заголовок', '<b>Жирный</b>', '<i>курсив</i>', '<ul>', '<li>Два</li>', 'Цитата'])
        assert.ok(html.includes(fragment), fragment);
});

test('escapes untrusted html and only permits web links', () => {
    const html = render('<img src=x> [ok](https://example.com) [bad](javascript:alert)');
    assert.ok(html.includes('&lt;img src=x&gt;'));
    assert.ok(html.includes('href="https://example.com"'));
    assert.ok(!html.includes('href="javascript:'));
    assert.equal(markdown.safeUrl('file:///etc/passwd'), false);
    assert.equal(markdown.safeUrl('https://example.com/" onclick="x'), false);
});

test('renders code literally, including an unfinished streaming fence', () => {
    const html = render('```cpp\nif (a < b) **x**\n');
    assert.ok(html.includes('<pre'));
    assert.ok(html.includes('a &lt; b'));
    assert.ok(html.includes('**x**'));
    assert.ok(render('use `x < y`').includes('x &lt; y'));
});

test('renders tables and handles incomplete markdown', () => {
    assert.ok(render('| A | B |\n| --- | --- |\n| 1 | 2 |').includes('<th>A</th>'));
    assert.ok(render('unfinished **bold').includes('unfinished **bold'));
    assert.ok(render('a_b_c').includes('a_b_c'));
    assert.ok(render('1. First\n2. Second').includes('<ol>'));
});
