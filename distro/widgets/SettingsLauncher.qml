import QtQuick
import org.kde.plasma.plasma5support as Plasma5Support

/** Opens our settings or, if they are not installed, those of Plasma. */
Plasma5Support.DataSource {
    engine: "executable"
    onNewData: source => disconnectSource(source)

    /** @p page is the id of a module or of a section of PlasmaCenter; only from our own code. */
    function open(page: string): void {
        connectSource(`plasmacenter ${page} || systemsettings ${page}`);
    }
}
