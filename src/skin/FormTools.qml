pragma Singleton

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

/** Rules shared by the two kinds of form that KDE modules use. */
QtObject {
    /** Wider controls go below the title instead of beside it. */
    readonly property real maxControlShare: 0.72

    function isToggle(item: Item): bool {
        return item instanceof T.CheckBox || item instanceof T.Switch;
    }

    /** Radio buttons often come in a row with a help button or some other detail. */
    function holdsRadio(item: Item): bool {
        return item instanceof T.RadioButton || item?.children[0] instanceof T.RadioButton;
    }

    /** Some modules leave empty items in their forms, or use them as space between rows. */
    function isEmpty(item: Item): bool {
        const isSpacer = item.children.length === 0 && item.toString().startsWith("QQuickItem(");
        return isSpacer || item.implicitHeight <= 0 && item.Layout.preferredHeight <= 0 && item.Layout.minimumHeight <= 0;
    }

    /** Puts the indicator of check boxes and switches at the right end, drawn as a switch. */
    function setTrailing(item: Item, trailing: bool): void {
        if (!isToggle(item)) {
            return;
        }
        item.LayoutMirroring.enabled = trailing;
        if (item.indicator && "asSwitch" in item.indicator) {
            item.indicator.asSwitch = trailing || item instanceof T.Switch;
        }
    }

    function preferredWidth(item: Item): real {
        const wanted = item.Layout.preferredWidth > 0 ? item.Layout.preferredWidth : item.implicitWidth;
        return Math.ceil(Math.max(item.Layout.minimumWidth, Math.min(wanted, item.Layout.maximumWidth)));
    }

    /** Width for a control at the right of its title, in a card with that much room. */
    function controlWidth(item: Item, room: real): real {
        const stretches = item.Layout.fillWidth || item instanceof T.Slider || item instanceof TextInput;
        return stretches ? Math.max(preferredWidth(item), Math.min(room * 0.45, 360)) : preferredWidth(item);
    }

    function fitsBeside(item: Item, controlWidth: real, titleWidth: real, room: real): bool {
        return !holdsRadio(item) && controlWidth <= room * maxControlShare && Math.min(titleWidth, room * 0.3) + controlWidth + 24 <= room;
    }

    /** Windows does not end titles with a colon. */
    function cleanTitle(title: string): string {
        return title.replace(/\s*[:：]\s*$/, "");
    }
}
