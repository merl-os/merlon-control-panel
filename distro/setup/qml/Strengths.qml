import QtQml

/**
 * What protects this computer, to be told while it is being prepared.
 *
 * Only what is true: what comes with the system, if its files are here, and what has been chosen in the page before.
 */
QtObject {
    readonly property var chosen: Setup.protects ? Setup.protection : ({})

    /** {id, icon, name, headline, detail}. Those that were chosen have a "parts": what has to be ready for them to work. */
    readonly property var all: [
        {
            id: "system",
            icon: "drive-harddisk",
            name: i18nc("@item what protects the computer", "System that cannot be altered"),
            headline: i18nc("@title", "Solid as a tower"),
            detail: i18nc("@info", "The heart of MerlOS is read-only: programs cannot change it behind your back."),
        },
        {
            id: "kernel",
            icon: "security-high",
            name: i18nc("@item what protects the computer", "Hardened kernel"),
            headline: i18nc("@title", "Armoured from the inside"),
            detail: i18nc("@info", "Your programs cannot look into the memory of the others, where your passwords go through."),
        },
        {
            id: "dumps",
            icon: "tools-report-bug",
            name: i18nc("@item what protects the computer", "Failures without a trace"),
            headline: i18nc("@title", "What fails tells nothing"),
            detail: i18nc("@info", "When a program crashes, what it had in memory is not left written on the disk."),
        },
        {
            id: "wifi",
            icon: "network-wireless",
            name: i18nc("@item what protects the computer", "Anonymous on every Wi-Fi"),
            headline: i18nc("@title", "Nobody follows your trail"),
            detail: i18nc("@info", "Each Wi-Fi network sees a different address, so they cannot recognise you from one to another."),
        },
        {
            id: "clipboard",
            icon: "klipper",
            name: i18nc("@item what protects the computer", "Clipboard that forgets"),
            headline: i18nc("@title", "Copy without worries"),
            detail: i18nc("@info", "What you copy, such as a password, is erased by itself after a while."),
        },
        {
            id: "updates",
            icon: "system-software-update",
            name: i18nc("@item what protects the computer", "Automatic updates"),
            headline: i18nc("@title", "Always up to date"),
            detail: i18nc("@info", "New versions are downloaded by themselves. If one does not convince you, you can go back to the previous one."),
        },
        {
            id: "dns",
            parts: ["dns"],
            icon: "preferences-system-network-server-dns",
            name: i18nc("@item what protects the computer", "Encrypted DNS"),
            headline: i18nc("@title", "Your visits are only yours"),
            detail: chosen.dns === "filtered"
                ? i18nc("@info", "Your internet provider no longer sees which websites you ask for, and advertisements and trackers are left out.")
                : i18nc("@info", "Your internet provider no longer sees which websites you ask for, and the dangerous ones do not load."),
        },
        {
            id: "vpn",
            parts: ["vpn"],
            icon: "preferences-system-network-vpn",
            name: i18nc("@item what protects the computer", "VPN"),
            headline: i18nc("@title", "A tunnel of your own"),
            detail: i18nc("@info", "What leaves your computer goes encrypted, also in the network of a café."),
        },
        {
            id: "sensor",
            parts: ["audit", "sensor"],
            icon: "preferences-security",
            name: i18nc("@item what protects the computer", "Watch over the programs"),
            headline: i18nc("@title", "A sentinel that does not sleep"),
            detail: i18nc("@info", "If a program goes for your keys or the passwords of your browser, you will know."),
        },
        {
            id: "firewall",
            parts: ["firewall"],
            icon: "preferences-security-firewall",
            name: i18nc("@item what protects the computer", "Firewall that asks"),
            headline: i18nc("@title", "You guard the gate"),
            detail: i18nc("@info", "No new program goes out to the internet without your permission."),
        },
    ].filter(one => one.parts ? isChosen(one.id) : Setup.builtIn.includes(one.id))

    function isChosen(id: string): bool {
        return id === "dns" ? (chosen.dns ?? "").length > 0
            : id === "vpn" ? chosen.vpn === "warp" && chosen.terms === true
            : chosen[id] === true;
    }
    function isReady(one: var): bool {
        return !one.parts || one.parts.every(part => Setup.turnedOn.includes(part));
    }
}
