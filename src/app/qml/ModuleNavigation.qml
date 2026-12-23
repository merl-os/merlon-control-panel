import QtQml
import org.kde.kirigami as Kirigami

/**
 * Makes the pages of a QML module part of our own navigation. Modules draw a title bar in each
 * page, with a "back" button in the ones after the first: both would repeat our breadcrumbs.
 * This leaves only the buttons of the bar or, if it has none, hides it.
 */
QtObject {
    id: root

    /** The Kirigami.PageRow in which KCMUtils shows the module. */
    required property var stack

    /** Some modules have two pages side by side, if there is room; those keep their titles. */
    readonly property bool singleColumn: stack.columnView.columnResizeMode === Kirigami.ColumnView.SingleColumn
    readonly property int current: singleColumn ? stack.currentIndex : stack.columnView.leadingVisibleItem?.Kirigami.ColumnView.index ?? 0

    /** Titles of the pages from the second one to the current one. */
    readonly property list<string> subpages: stack.items.slice(1, current + 1).map(page => page.title)

    /** Goes back until only that many subpages are left. */
    function openSubpage(depth: int): void {
        stack.currentIndex = current;
        while (current > depth) {
            const before = current;
            // Not by changing the index: modules may want to know, or to refuse.
            stack.goBack();
            if (current >= before) {
                break;
            }
        }
    }

    readonly property Binding backButtonBinding: Binding {
        target: root.stack.globalToolBar
        property: "showNavigationButtons"
        value: Kirigami.ApplicationHeaderStyle.NoNavigationButtons
    }

    readonly property Instantiator pages: Instantiator {
        model: root.stack.depth

        QtObject {
            id: entry

            required property int index

            readonly property var page: root.stack.items[index] ?? null
            readonly property bool repeatsOurs: page !== null && (root.singleColumn || root.stack.depth === 1)
            readonly property bool hasActions: page?.actions?.some(action => action?.visible) ?? false
            /** Modules can put something else there, such as a search field. */
            property bool plainTitle: false

            Component.onCompleted: plainTitle = page?.titleDelegate?.url.toString().endsWith("/controls/Page.qml") ?? false

            readonly property Binding toolBarBinding: Binding {
                target: entry.page
                when: entry.repeatsOurs && !entry.hasActions
                property: "globalToolBarStyle"
                value: Kirigami.ApplicationHeaderStyle.None
            }
            // Kirigami shows the title on its own if there is no bar and this has changed.
            readonly property Binding titleBinding: Binding {
                target: entry.page
                when: entry.repeatsOurs && entry.hasActions && entry.plainTitle
                property: "titleDelegate"
                value: null
            }
        }
    }
}
