import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** Stands in for the desktop style's SwitchIndicator. */
Item {
    id: root

    property T.AbstractButton control
    /** Accepted from our FormLayout, for the same reason as in CheckIndicator. */
    property bool asSwitch: true

    implicitWidth: 40
    implicitHeight: 20
    opacity: control?.enabled ?? true ? 1 : 0.45

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    SwitchTrack {
        button: root.control
        position: root.control?.pressed ? (root.control as T.Switch)?.position ?? 0 : root.control?.checked ? 1 : 0
    }
}
