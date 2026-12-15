import QtQuick 2.0
import QtTest 1.1
import "../../qml/features/chat" as Chat

TestCase {
    name: "CodeBlock"
    width: 400
    height: 300

    Chat.CodeBlock {
        id: block
        width: 180
        code: "def example():\n    return 'a very long line of code that must stay inside the card'"
    }

    function test_long_line_scrolls() {
        wait(0);
        var viewport = null;
        for (var i = 0; i < block.children.length; ++i) {
            if (block.children[i].contentWidth !== undefined) viewport = block.children[i];
        }
        verify(viewport !== null);
        compare(viewport.width, block.width);
        verify(viewport.clip);
        verify(viewport.contentWidth > viewport.width);
        viewport.contentX = 20;
        compare(viewport.contentX, 20);
    }
}
