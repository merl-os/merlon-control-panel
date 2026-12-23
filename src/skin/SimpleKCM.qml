import QtQuick
import org.kde.kirigami as Kirigami
import "qrc:/qt/qml/org/plasmacenter/skin/original/kcmutils" as Original
import org.plasmacenter.skin

/** KCMUtils' page for forms, without the line under its header and always with the same background. */
Original.SimpleKCM {
    id: skinnedPage

    // Some modules ask for the colors of lists for the whole page.
    background: Rectangle {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        color: Kirigami.Theme.backgroundColor
    }

    Component.onCompleted: SkinTools.hideSeparators(header)
}
