import QtQuick
import org.kde.plasma.plasma5support as Plasma5Support

/** When the clipboard is cleared on its own. Merlon Security does it, and its settings are the ones that change here. */
Plasma5Support.DataSource {
    id: root

    /** Whether somebody is looking. */
    property bool active: false
    /** Without Security, or with one from before this, there is nothing to choose. */
    property bool known: false
    /** 0 if never. */
    property int seconds: 0
    /** Whether what clears it is running. */
    property bool watched: false
    /** The ones to choose from, and the one in use if it is another. */
    readonly property var times: [...new Set([30, 60, 300, 900, 3600, seconds])].filter(time => time > 0).sort((a, b) => a - b).concat(0)

    // An installation of only one user has it in there, where the session may not look.
    readonly property string program: 'PATH="$PATH:$HOME/.local/bin" aegisctl privacy clipboard'
    readonly property string question: `${program} --json`

    function textOf(time: int): string {
        return time === 0 ? i18nc("@item:inlistbox when the clipboard is cleared", "Never")
            : time % 3600 === 0 ? i18ncp("@item:inlistbox time until the clipboard is cleared", "%1 hour", "%1 hours", time / 3600)
            : time % 60 === 0 ? i18ncp("@item:inlistbox time until the clipboard is cleared", "%1 minute", "%1 minutes", time / 60)
            : i18ncp("@item:inlistbox time until the clipboard is cleared", "%1 second", "%1 seconds", time);
    }
    function choose(time: int): void {
        // And then how it is, whether it could be changed or not.
        connectSource(`${program} ${time}; ${question}`);
    }

    engine: "executable"
    onActiveChanged: {
        if (active) {
            connectSource(question);
        }
    }
    onNewData: (source, data) => {
        disconnectSource(source);
        let answer = null;
        try {
            answer = JSON.parse(String(data.stdout).trim().split("\n").pop());
        } catch (error) {
            // It is not installed.
        }
        known = Number.isInteger(answer?.seconds);
        seconds = answer?.seconds ?? 0;
        watched = answer?.watched ?? false;
    }
}
