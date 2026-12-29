#include "taskbar.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QJsonDocument>

using namespace Qt::StringLiterals;

namespace
{
/**
 * Plasma only has icons of some sizes, and the taskbar uses the largest that fits: 22, 32 or 48.
 * These heights leave the same room around each one.
 */
int heightFor(Taskbar::Size size)
{
    switch (size) {
    case Taskbar::Small:
        return 38;
    case Taskbar::Large:
        return 68;
    default:
        return 52;
    }
}

constexpr int s_spacing = 1;
constexpr int s_systemIconSize = 20;

/** Every bar with applications, in case there is one on each screen. %1 is what to do with them. */
const auto s_script = uR"((function() {
const bars = panels().filter(p => p.widgets("org.kde.plasma.icontasks").length > 0);
const inside = (...types) => [].concat(...bars.map(p => p.widgets().filter(w => types.includes(w.type))));
const tasks = inside("org.kde.plasma.icontasks");
const trays = inside("org.plasmacenter.tray", "org.kde.plasma.systemtray");
const own = inside("org.plasmacenter.tray", "org.plasmacenter.clipboard", "org.plasmacenter.quicksettings", "org.plasmacenter.notifications");
const read = (list, key, fallback) => {
    if (list.length === 0) {
        return fallback;
    }
    list[0].currentConfigGroup = ["General"];
    return list[0].readConfig(key, fallback);
};
let corner = inside("org.plasmacenter.showdesktop").length > 0;
const showCorner = shown => {
    if (shown) {
        // At the end, only in the bars of the distribution.
        bars.filter(p => p.widgets().some(w => w.type.startsWith("org.plasmacenter."))).forEach(p => {
            if (p.widgets("org.plasmacenter.showdesktop").length === 0) {
                p.addWidget("org.plasmacenter.showdesktop");
            }
            corner = true;
        });
    } else {
        inside("org.plasmacenter.showdesktop").forEach(w => w.remove());
        corner = false; // they are still in the list until later
    }
};
const write = (list, key, value) => list.forEach(w => {
    w.currentConfigGroup = ["General"];
    w.writeConfig(key, value);
    w.reloadConfig();
});
let clipboard = inside("org.plasmacenter.clipboard").length > 0;
const showClipboard = shown => {
    if (shown) {
        const size = read(own, "iconSize", 20);
        bars.forEach(p => {
            const next = p.widgets().find(w => w.type === "org.plasmacenter.quicksettings" || w.type === "org.plasmacenter.notifications");
            if (next && p.widgets("org.plasmacenter.clipboard").length === 0) {
                const place = next.index;
                const added = p.addWidget("org.plasmacenter.clipboard");
                added.index = place;
                clipboard = true;
                write([added], "iconSize", size);
            }
        });
    } else {
        inside("org.plasmacenter.clipboard").forEach(w => w.remove());
        clipboard = false; // they are still in the list until later
    }
    // One of the two has to be there, or Plasma keeps no history. A text is a list that did not come as such.
    const id = "org.kde.plasma.clipboard";
    inside("org.plasmacenter.tray").forEach(w => {
        const items = String(read([w], "extraItems", "")).split(",").filter(item => item.length > 0 && item !== id);
        write([w], "extraItems", shown ? items : items.concat(id));
    });
};
%1
print(JSON.stringify({
    bars: bars.length,
    height: bars.length > 0 ? bars[0].height : 0,
    spacing: Number(read(tasks, "iconSpacing", 1)),
    own: own.length,
    trays: trays.length,
    clipboard,
    systemIconSize: Number(read(own, "iconSize", 20)),
    showsAll: String(read(trays, "showAllItems", false)) === "true",
    corner
}));
})())"_s;
}

Taskbar::Taskbar(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
}

bool Taskbar::isAvailable() const
{
    return m_state["bars"_L1].toInt() > 0;
}

Taskbar::Size Taskbar::size() const
{
    // Any other height that the user has given it is that of the icons that fit.
    const int height = m_state["height"_L1].toInt(heightFor(Medium));
    return height < 40 ? Small : height < 56 ? Medium : Large;
}

void Taskbar::setSize(Size size)
{
    run(u"bars.forEach(p => p.height = %1);"_s.arg(heightFor(size)));
}

int Taskbar::spacing() const
{
    return m_state["spacing"_L1].toInt(s_spacing);
}

void Taskbar::setSpacing(int spacing)
{
    run(u"write(tasks, 'iconSpacing', %1);"_s.arg(std::clamp(spacing, 0, 3)));
}

int Taskbar::systemIconSize() const
{
    return m_state["systemIconSize"_L1].toInt(s_systemIconSize);
}

void Taskbar::setSystemIconSize(int size)
{
    run(u"write(own, 'iconSize', %1);"_s.arg(std::clamp(size, 16, 32)));
}

bool Taskbar::hasOwnIcons() const
{
    return m_state["own"_L1].toInt() > 0;
}

bool Taskbar::showsClipboard() const
{
    return m_state["clipboard"_L1].toBool();
}

void Taskbar::setShowsClipboard(bool shown)
{
    run(u"showClipboard(%1);"_s.arg(shown ? "true"_L1 : "false"_L1));
}

bool Taskbar::hasTray() const
{
    return m_state["trays"_L1].toInt() > 0;
}

bool Taskbar::showsAll() const
{
    return m_state["showsAll"_L1].toBool();
}

void Taskbar::setShowsAll(bool all)
{
    run(u"write(trays, 'showAllItems', %1);"_s.arg(all ? "true"_L1 : "false"_L1));
}

bool Taskbar::showsDesktopButton() const
{
    return m_state["corner"_L1].toBool();
}

void Taskbar::setShowsDesktopButton(bool shown)
{
    run(u"showCorner(%1);"_s.arg(shown ? "true"_L1 : "false"_L1));
}

bool Taskbar::isDefault() const
{
    return !isAvailable()
        || (m_state["height"_L1].toInt() == heightFor(Medium) && spacing() == s_spacing && systemIconSize() == s_systemIconSize && !showsAll()
            && ((showsClipboard() && showsDesktopButton()) || !hasOwnIcons()));
}

void Taskbar::refresh()
{
    run({});
}

void Taskbar::reset()
{
    run(u"bars.forEach(p => p.height = %1); write(tasks, 'iconSpacing', %2); write(own, 'iconSize', %3); write(trays, 'showAllItems', false); showClipboard(true); showCorner(true);"_s
            .arg(heightFor(Medium))
            .arg(s_spacing)
            .arg(s_systemIconSize));
}

void Taskbar::chooseIcons()
{
    run(u"if (trays.length > 0) { trays[0].showConfigurationInterface(); }"_s);
}

void Taskbar::run(const QString &change)
{
    auto message = QDBusMessage::createMethodCall(u"org.kde.plasmashell"_s, u"/PlasmaShell"_s, u"org.kde.PlasmaShell"_s, u"evaluateScript"_s);
    // Without it, asking would start another desktop where there is none.
    message.setAutoStartService(false);
    message << s_script.arg(change);
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<QString> reply = *watcher;
        if (reply.isError()) {
            qWarning() << "Plasma did not answer about the taskbar:" << reply.error().message();
        }
        m_state = reply.isError() ? QJsonObject() : QJsonDocument::fromJson(reply.value().toUtf8()).object();
        // Also when nothing has changed: a control may be showing what could not be done.
        Q_EMIT changed();
    });
}
