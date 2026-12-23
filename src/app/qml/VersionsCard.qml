import QtQuick
import org.plasmacenter.core

/** Versions of the system that are on the disk. */
ExpandingCard {
    text: i18nc("@title", "Installed versions of the system")
    description: i18nc("@info", "If an update goes wrong, the previous one can be chosen when the computer starts")
    glyph: "history"
    details: Updates.versions.map(version => {
        if (version.pending) {
            return i18nc("@info %1 is a version and %2 a date", "%1, from %2 (after restarting)", version.version, version.installed);
        }
        return version.booted ? i18nc("@info %1 is a version and %2 a date", "%1, from %2 (in use)", version.version, version.installed)
                              : i18nc("@info %1 is a version and %2 a date", "%1, from %2", version.version, version.installed);
    })
}
