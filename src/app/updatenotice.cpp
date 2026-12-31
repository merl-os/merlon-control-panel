#include "updatenotice.h"

#include "updates.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QProcess>
#include <QTimer>

#include <algorithm>
#include <chrono>

using namespace Qt::StringLiterals;

namespace
{
const auto s_service = u"org.freedesktop.Notifications"_s;
const auto s_path = u"/org/freedesktop/Notifications"_s;
constexpr int s_named = 3;
/** Somebody has to be there for the buttons to do something. */
constexpr auto s_wait = std::chrono::minutes(10);

KConfigGroup state()
{
    return KSharedConfig::openStateConfig()->group(u"Updates"_s);
}
constexpr auto s_notified = "Notified";

bool isAboutRestarting(const QList<UpdateNotice::Fact> &facts)
{
    return std::ranges::any_of(facts, &UpdateNotice::Fact::restart);
}
}

UpdateNotice::UpdateNotice(Updates *updates, bool automatic, QObject *parent)
    : QObject(parent)
    , m_updates(updates)
    , m_automatic(automatic)
{
    connect(m_updates, &Updates::changed, this, &UpdateNotice::look);
}

void UpdateNotice::start()
{
    m_updates->check();
}

QList<UpdateNotice::Fact> UpdateNotice::facts(const QVariantList &items, const QVariantList &optionalItems, const QVariantList &versions, bool automatic)
{
    QList<Fact> result;
    QString used;
    for (const QVariant &version : versions) {
        if (const QVariantMap map = version.toMap(); map[u"booted"_s].toBool()) {
            used = map[u"version"_s].toString();
        }
    }
    for (const QVariant &version : versions) {
        const QVariantMap map = version.toMap();
        const QString name = map[u"version"_s].toString();
        // With the same version, what is waiting are packages that somebody has just added or removed, and they know.
        if (map[u"pending"_s].toBool() && name != used) {
            result.append({.id = "restart "_L1 + name, .name = name, .restart = true});
        }
    }
    for (const QVariant &item : items) {
        const QVariantMap map = item.toMap();
        const QString id = map[u"id"_s].toString();
        const QString name = map[u"name"_s].toString();
        const bool system = id == "system"_L1;
        if (system && automatic) {
            continue;
        }
        // How many packages there are changes every day; the version of the system is in its name.
        result.append({.id = id + u' ' + (system ? name : map[u"detail"_s].toString()), .name = name});
    }
    for (const QVariant &item : optionalItems) {
        const QVariantMap map = item.toMap();
        result.append({.id = map[u"id"_s].toString() + u' ' + map[u"detail"_s].toString(),
                       .name = i18nc("@info notification %1 is a device", "Firmware of %1", map[u"name"_s].toString())});
    }
    return result;
}

QList<UpdateNotice::Fact> UpdateNotice::fresh(const QList<Fact> &facts, const QStringList &said)
{
    QList<Fact> result;
    std::ranges::copy_if(facts, std::back_inserter(result), [&said](const Fact &fact) {
        return !said.contains(fact.id);
    });
    return result;
}

QString UpdateNotice::title(const QList<Fact> &facts)
{
    return isAboutRestarting(facts) ? i18nc("@title:window notification", "Restart to finish updating")
                                    : i18ncp("@title:window notification", "%1 update available", "%1 updates available", int(facts.size()));
}

QString UpdateNotice::text(const QList<Fact> &facts)
{
    if (const auto ready = std::ranges::find_if(facts, &Fact::restart); ready != facts.end()) {
        return i18nc("@info notification", "Version %1 of the system is ready, and will be used after restarting.", ready->name);
    }
    QStringList names;
    for (const Fact &fact : facts) {
        names << fact.name;
    }
    const qsizetype more = names.size() - s_named;
    if (more <= 0) {
        return names.join(u", "_s);
    }
    return i18nc("@info notification %1 is a list of updates and %2 a number", "%1 and %2 more", QStringList(names.first(s_named)).join(u", "_s), more);
}

void UpdateNotice::look()
{
    if (m_looked || m_updates->state() == Updates::Unknown || m_updates->state() == Updates::Checking) {
        return;
    }
    m_looked = true;
    const QList<Fact> all = facts(m_updates->items(), m_updates->optionalItems(), m_updates->versions(), m_automatic);
    const QStringList before = ::state().readEntry(s_notified, QStringList());
    QStringList said;
    for (const Fact &fact : all) {
        said << fact.id;
    }
    // Without network not everything is known, and nothing is forgotten.
    if (!m_updates->error().isEmpty()) {
        said += before;
        said.removeDuplicates();
    }
    const QList<Fact> unsaid = fresh(all, before);
    if (unsaid.isEmpty()) {
        ::state().writeEntry(s_notified, said);
        Q_EMIT finished();
        return;
    }
    notify(unsaid, said);
}

void UpdateNotice::notify(const QList<Fact> &facts, const QStringList &said)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(s_service, s_path, s_service, u"ActivationToken"_s, this, SLOT(allowed(uint, QString)));
    bus.connect(s_service, s_path, s_service, u"ActionInvoked"_s, this, SLOT(invoked(uint, QString)));
    bus.connect(s_service, s_path, s_service, u"NotificationClosed"_s, this, SLOT(closed(uint)));
    QStringList actions{u"default"_s, i18nc("@action:button opens the page of the updates", "See updates")};
    if (isAboutRestarting(facts)) {
        actions << u"restart"_s << i18nc("@action:button", "Restart now");
    }
    auto message = QDBusMessage::createMethodCall(s_service, s_path, s_service, u"Notify"_s);
    message << i18nc("@title application name", "Settings") << 0U << u"system-software-update"_s << title(facts) << text(facts).toHtmlEscaped() << actions
            << QVariantMap{{u"desktop-entry"_s, u"plasmacenter"_s}} << -1;
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, said] {
        const QDBusPendingReply<uint> reply = *watcher;
        if (reply.isError()) {
            qWarning("%s", qPrintable(reply.error().message()));
            Q_EMIT finished();
            return;
        }
        m_id = reply.value();
        // It is written to the disk when the program ends.
        ::state().writeEntry(s_notified, said);
        QTimer::singleShot(s_wait, this, &UpdateNotice::finished);
    });
}

void UpdateNotice::allowed(uint id, const QString &token)
{
    if (id == m_id) {
        m_token = token;
    }
}

void UpdateNotice::invoked(uint id, const QString &action)
{
    if (id != m_id) {
        return;
    }
    if (action == "restart"_L1) {
        // closed() comes too, and gives it time to be sent.
        m_updates->restart();
        return;
    }
    // Out of the service that this is part of: it ends now, and everything in it with it.
    QStringList arguments{u"--user"_s, u"--collect"_s, u"--quiet"_s, u"--slice=app.slice"_s};
    if (!m_token.isEmpty()) {
        arguments.append("--setenv=XDG_ACTIVATION_TOKEN="_L1 + m_token);
    }
    const QString program = QCoreApplication::applicationFilePath();
    if (!QProcess::startDetached(u"systemd-run"_s, arguments + QStringList{program, u"update"_s})) {
        QProcess::startDetached(program, {u"update"_s});
    }
    Q_EMIT finished();
}

void UpdateNotice::closed(uint id)
{
    if (id == m_id) {
        // Its buttons also close it, and the order is not known.
        QTimer::singleShot(std::chrono::seconds(1), this, &UpdateNotice::finished);
    }
}
