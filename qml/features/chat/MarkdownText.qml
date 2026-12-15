import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/style" as Style
import "Markdown.js" as Markdown

Item {
    id: root
    property string sourceText: ""
    property bool markdown: true
    property bool streaming: false
    property bool ready: false
    property color textColor: Style.AppStyle.text
    height: bodyColumn.height

    function updateText() {
        if (!ready) return;
        var colors = {
            code: String(Style.AppStyle.markdownCode),
            link: String(Style.AppStyle.markdownLink),
            quote: String(Style.AppStyle.markdownQuote)
        };
        var parts = markdown ? Markdown.splitBlocks(sourceText) : [{ kind: "text", text: sourceText }];
        while (blockModel.count > parts.length) blockModel.remove(blockModel.count - 1);
        for (var i = 0; i < parts.length; ++i) {
            var part = parts[i];
            var entry = {
                kind: part.kind,
                text: part.kind === "code" || !markdown ? part.text : Markdown.render(part.text, colors)
            };
            if (i >= blockModel.count) blockModel.append(entry);
            else {
                if (blockModel.get(i).kind !== entry.kind) blockModel.setProperty(i, "kind", entry.kind);
                if (blockModel.get(i).text !== entry.text) blockModel.setProperty(i, "text", entry.text);
            }
        }
    }

    onSourceTextChanged: {
        if (streaming && markdown) {
            if (!renderTimer.running) renderTimer.start();
        } else {
            renderTimer.stop();
            updateText();
        }
    }
    onStreamingChanged: {
        if (!streaming) {
            renderTimer.stop();
            updateText();
        }
    }
    onMarkdownChanged: updateText()
    Component.onCompleted: { ready = true; updateText(); }

    Connections {
        target: Style.AppStyle
        onDarkChanged: root.updateText()
    }
    Timer {
        id: renderTimer
        interval: 120
        onTriggered: root.updateText()
    }
    ListModel { id: blockModel }

    Column {
        id: bodyColumn
        width: parent.width
        spacing: Style.AppStyle.paddingSmall
        Repeater {
            model: blockModel
            delegate: Item {
                id: part
                property string kind: model.kind
                property string value: model.text
                width: bodyColumn.width
                height: kind === "code" ? codeBlock.height : bodyText.height

                CodeBlock {
                    id: codeBlock
                    visible: part.kind === "code"
                    width: parent.width
                    code: visible ? part.value : ""
                }
                Label {
                    id: bodyText
                    visible: part.kind !== "code"
                    width: parent.width
                    text: visible ? part.value : ""
                    textFormat: root.markdown ? Text.RichText : Text.PlainText
                    wrapMode: Text.Wrap
                    font.pixelSize: Style.AppStyle.fontSizeSmall
                    color: root.textColor
                    onLinkActivated: {
                        if (Markdown.safeUrl(link)) Qt.openUrlExternally(link);
                    }
                }
            }
        }
    }
}
