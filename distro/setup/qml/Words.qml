import QtQuick
import org.kde.kirigami as Kirigami

/** Text with the font of the theme. */
Text {
    property bool small: false
    property bool strong: false
    property bool dim: false

    font.family: Kirigami.Theme.defaultFont.family
    font.pointSize: small ? Kirigami.Theme.smallFont.pointSize : Kirigami.Theme.defaultFont.pointSize
    font.weight: strong ? Font.DemiBold : Font.Normal
    color: Look.text
    opacity: dim ? 0.7 : 1
    wrapMode: Text.Wrap
    textFormat: Text.PlainText
}
