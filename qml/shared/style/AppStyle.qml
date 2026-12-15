pragma Singleton
import QtQuick 2.0

QtObject {
    property bool dark: true

    readonly property real horizontalPageMargin: 32
    readonly property real paddingExtraSmall: 8
    readonly property real paddingSmall: 16
    readonly property real paddingMedium: 24
    readonly property real paddingLarge: 32
    readonly property real fontSizeExtraSmall: 22
    readonly property real fontSizeControl: 28
    readonly property real fontSizeSmall: 32
    readonly property real fontSizeMedium: 36
    readonly property real fontSizeLarge: 42
    readonly property real fontSizeExtraLarge: 48
    readonly property real itemSizeExtraSmall: 88
    readonly property real itemSizeSmall: 96
    readonly property real itemSizeMedium: 112

    readonly property color background: dark ? "#111116" : "#f4f3f9"
    readonly property color surface: dark ? "#222229" : "#ffffff"
    readonly property color raised: dark ? "#2e2e38" : "#eae8f2"
    readonly property color border: dark ? "#41414d" : "#d5d1e3"
    readonly property color text: dark ? "#f7f5fc" : "#242131"
    readonly property color secondary: dark ? "#bdb9cd" : "#625b74"
    readonly property color accent: dark ? "#c5b6ff" : "#6145a6"
    readonly property color accentText: dark ? "#291b49" : "#ffffff"
    readonly property color positive: dark ? "#bce899" : "#346426"
    readonly property color positiveSoft: dark ? "#26372b" : "#e4f2dd"
    readonly property color negative: dark ? "#ffb8b1" : "#a12a37"
    readonly property color negativeSoft: dark ? "#452b32" : "#fde9ec"
    readonly property color heroTop: dark ? "#43385f" : "#e5ddfa"
    readonly property color heroBottom: dark ? "#292535" : "#f0ebfa"
    readonly property color violet: "#d1c5ff"
    readonly property color mint: "#c1efd8"
    readonly property color peach: "#ffd1b8"
    readonly property color tintText: "#282035"
    readonly property color markdownCode: dark ? "#34323f" : "#e9e5f4"
    readonly property color markdownLink: dark ? "#c5b6ff" : "#56359d"
    readonly property color markdownQuote: dark ? "#bdb9cd" : "#625b74"

    function modelTint(id) {
        var seed = 0;
        for (var i = 0; i < id.length; ++i) seed += id.charCodeAt(i);
        return [violet, mint, peach][seed % 3];
    }
}
