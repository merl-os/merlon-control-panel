import QtQuick
import org.plasmacenter.core

/** One update, which opens to show what it changes if that is known. */
ExpandingCard {
    id: root

    /** One of Updates.items. */
    required property var update
    /** Whether those of its list are being installed. */
    required property bool installing

    text: update.name
    description: update.detail
    glyph: update.glyph
    icon.name: update.icon
    details: update.changes
    status: {
        if (!installing) {
            return "";
        }
        return update.current ? Updates.step : i18nc("@info:status of an update", "Waiting");
    }
}
