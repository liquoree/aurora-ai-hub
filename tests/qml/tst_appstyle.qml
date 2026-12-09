import QtQuick 2.0
import QtTest 1.1
import "../../qml/shared/style" as Style

TestCase {
    name: "AppStyle"
    property color boundBackground: Style.AppStyle.background

    function cleanup() { Style.AppStyle.dark = true; }

    function channel(value) {
        return value <= 0.04045 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4);
    }
    function luminance(color) {
        return 0.2126 * channel(color.r) + 0.7152 * channel(color.g) + 0.0722 * channel(color.b);
    }
    function contrast(first, second) {
        var a = luminance(first);
        var b = luminance(second);
        return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);
    }
    function test_text_contrast_data() {
        return [{ tag: "dark", dark: true }, { tag: "light", dark: false }];
    }
    function test_text_contrast(row) {
        Style.AppStyle.dark = row.dark;
        wait(0);
        var style = Style.AppStyle;
        var pairs = [
            [style.text, style.background], [style.secondary, style.background],
            [style.text, style.surface], [style.secondary, style.surface],
            [style.text, style.heroTop], [style.secondary, style.heroTop],
            [style.accentText, style.accent], [style.secondary, style.raised],
            [style.positive, style.positiveSoft], [style.negative, style.negativeSoft],
            [style.tintText, style.violet], [style.tintText, style.mint], [style.tintText, style.peach]
        ];
        for (var i = 0; i < pairs.length; ++i) {
            var ratio = contrast(pairs[i][0], pairs[i][1]);
            verify(ratio >= 4.5, "Пара " + i + ": " + pairs[i][0] + " / " + pairs[i][1] + " = " + ratio);
        }
    }
    function test_theme_updates_existing_bindings() {
        Style.AppStyle.dark = true;
        wait(0);
        var darkBackground = boundBackground.toString();
        Style.AppStyle.dark = false;
        tryVerify(function() { return boundBackground.toString() !== darkBackground; });
        verify(Qt.colorEqual(boundBackground, Style.AppStyle.background));
    }
    function test_compact_design_tokens() {
        var style = Style.AppStyle;
        compare(style.fontSizeSmall, 32);
        compare(style.fontSizeExtraSmall, 22);
        compare(style.horizontalPageMargin, 32);
        compare(style.paddingExtraSmall, 8);
        verify(style.itemSizeExtraSmall >= 88);
    }
}
