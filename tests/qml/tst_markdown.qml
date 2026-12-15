import QtQuick 2.0
import QtTest 1.1
import "../../qml/features/chat/Markdown.js" as Markdown

TestCase {
    name: "Markdown"
    property var colors: ({ code: "#34323f", link: "#c5b6ff", quote: "#bdb9cd" })

    function test_rich_text() {
        var html = Markdown.render("# Title\n\n**bold** and `code`\n\n- one\n- two", colors);
        verify(html.indexOf("font-size:") >= 0);
        verify(html.indexOf("<b>bold</b>") >= 0);
        verify(html.indexOf("<li>two</li>") >= 0);
    }

    function test_unsafe_input() {
        var html = Markdown.render("<script> [link](javascript:alert)", colors);
        verify(html.indexOf("&lt;script&gt;") >= 0);
        verify(html.indexOf("<script>") < 0);
        verify(html.indexOf('href="javascript:') < 0);
    }

    function test_streaming_code() {
        var html = Markdown.render("```\na < b", colors);
        verify(html.indexOf("<pre") >= 0);
        verify(html.indexOf("a &lt; b") >= 0);
    }
}
