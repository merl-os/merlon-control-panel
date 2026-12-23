pragma Singleton

import QtQuick
import org.kde.kirigami as Kirigami

QtObject {
    /** Windows 11 sets things apart with space, not with lines. */
    function hideSeparators(parent: Item): void {
        for (const child of parent?.children ?? []) {
            if (child instanceof Kirigami.Separator) {
                child.visible = false;
            }
        }
    }
}
