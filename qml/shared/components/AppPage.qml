import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Page {
    backgroundColor: Style.AppStyle.background
    palette.colorScheme: Style.AppStyle.dark ? Theme.LightOnDark : Theme.DarkOnLight
    palette.primaryColor: Style.AppStyle.text
    palette.secondaryColor: Style.AppStyle.secondary
    palette.highlightColor: Style.AppStyle.accent
    palette.secondaryHighlightColor: Style.AppStyle.secondary
    palette.highlightBackgroundColor: Style.AppStyle.accent
    palette.overlayBackgroundColor: Style.AppStyle.background
    palette.errorColor: Style.AppStyle.negative
}
