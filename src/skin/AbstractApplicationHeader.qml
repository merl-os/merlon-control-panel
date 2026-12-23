import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kirigami.templates as KT
import org.plasmacenter.skin

/** Bar with a module's buttons, blended with the page: no colour of its own, no line. */
KT.AbstractApplicationHeader {
    id: skinnedHeader

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    background: Item {}

    Component.onCompleted: SkinTools.hideSeparators(skinnedHeader)
}
