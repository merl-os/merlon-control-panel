import QtQml
import org.kde.kirigami as Kirigami

/**
 * QML modules draw a title bar of their own, which repeats our breadcrumb. This
 * removes the title from their first page and, if the bar has no buttons either,
 * the whole bar. Subpages keep it: it is where their "back" button lives.
 */
QtObject {
    id: root

    /** The Kirigami.PageRow in which KCMUtils shows the module. */
    required property var stack

    readonly property var page: stack.depth === 1 ? stack.items[0] : null
    readonly property bool hasActions: page?.actions?.some(action => action?.visible) ?? false

    readonly property Binding titleBinding: Binding {
        target: root.page
        when: root.page !== null
        property: "title"
        value: ""
    }
    readonly property Binding toolBarBinding: Binding {
        target: root.page
        when: root.page !== null && !root.hasActions
        property: "globalToolBarStyle"
        value: Kirigami.ApplicationHeaderStyle.None
    }
}
