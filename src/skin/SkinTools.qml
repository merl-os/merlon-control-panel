pragma Singleton

import QtQuick
import org.kde.kirigami as Kirigami

/** What our pages do to the contents that modules and KDE's own pages put in them. */
QtObject {
    id: root

    /** Lists have a background of their own in Plasma, and the page's in Windows 11. */
    function clearBackdrops(parent: Item, depth: int): void {
        for (const child of parent?.children ?? []) {
            if (child instanceof Rectangle && Qt.colorEqual(child.color, viewColors.Kirigami.Theme.backgroundColor)) {
                child.color = "transparent";
            }
            if (depth > 1) {
                clearBackdrops(child, depth - 1);
            }
        }
    }

    readonly property Item viewColors: Item {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.View
    }

    /** Windows 11 sets things apart with space, not with lines. */
    function hideSeparators(parent: Item): void {
        for (const child of parent?.children ?? []) {
            if (child instanceof Kirigami.Separator) {
                child.visible = false;
            }
        }
    }
}
