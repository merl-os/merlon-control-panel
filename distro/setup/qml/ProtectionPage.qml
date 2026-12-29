import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

Page {
    id: page

    readonly property var chosen: Setup.protection

    art: "protection"
    title: i18nc("@title", "Protect this computer")
    detail: i18nc("@info", "What is on is what we recommend. What you leave off will not bother you with warnings, and you can turn it on at any time in Security.")
    ready: chosen.vpn !== "warp" || chosen.terms

    function choose(what: var): void {
        Setup.protection = Object.assign({}, chosen, what);
    }

    QQC2.ScrollView {
        id: scroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth
        QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

        ColumnLayout {
            // The bar only takes room when there is something below.
            width: scroll.availableWidth - (scroll.contentHeight > scroll.height ? 14 : 0)
            spacing: 8

            SwitchRow {
                icon: "preferences-system-network-server-dns"
                title: i18nc("@option:check", "Encrypted DNS")
                detail: i18nc("@info", "Your internet provider no longer sees which websites you visit, and the dangerous ones do not load.")
                on: page.chosen.dns.length > 0
                onSwitched: on => page.choose({dns: on ? "filtered" : ""})

                QQC2.CheckBox {
                    text: i18nc("@option:check", "Block advertisements and trackers too")
                    checked: page.chosen.dns === "filtered"
                    onToggled: page.choose({dns: checked ? "filtered" : "encrypted"})
                }
            }
            SwitchRow {
                icon: "preferences-security-firewall"
                title: i18nc("@option:check", "Ask me before a program connects")
                detail: i18nc("@info", "The first time that each one wants to use the internet, you decide. It asks more on the first days.")
                visible: Setup.hasFirewall
                on: page.chosen.firewall ?? false
                onSwitched: on => page.choose({firewall: on})
            }
            SwitchRow {
                icon: "preferences-security"
                title: i18nc("@option:check", "Watch for suspicious programs")
                detail: i18nc("@info", "Warns you if one reads your keys or the passwords of your browser. Nothing leaves this computer.")
                on: page.chosen.sensor
                onSwitched: on => page.choose({sensor: on, audit: on})
            }
            SwitchRow {
                icon: "preferences-system-network-vpn"
                title: i18nc("@option:check", "Free VPN of Cloudflare, WARP")
                detail: i18nc("@info", "Encrypts all that leaves your computer, for example in the network of a café. If you already have another VPN, set it up later in Security.")
                visible: Setup.hasWarp
                on: page.chosen.vpn === "warp"
                onSwitched: on => page.choose({vpn: on ? "warp" : "", terms: false})

                RowLayout {
                    Layout.fillWidth: true

                    QQC2.CheckBox {
                        Layout.fillWidth: true
                        text: i18nc("@option:check", "I accept the terms of Cloudflare")
                        checked: page.chosen.terms
                        onToggled: page.choose({terms: checked})
                    }
                    Words {
                        text: "cloudflare.com/application/terms"
                        small: true
                        dim: true
                    }
                }
            }
        }
    }
}
