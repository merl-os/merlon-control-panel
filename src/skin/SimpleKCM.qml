import QtQuick
import "qrc:/qt/qml/org/plasmacenter/skin/original/kcmutils" as Original
import org.plasmacenter.skin

/** KCMUtils' page for forms, without the line under its header. */
Original.SimpleKCM {
    id: skinnedPage

    Component.onCompleted: SkinTools.hideSeparators(header)
}
