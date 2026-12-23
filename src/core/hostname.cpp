#include "hostname.h"

#include <KLocalizedString>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QRegularExpression>
#include <QSysInfo>

#include <limits>

using namespace Qt::StringLiterals;

namespace
{
const auto s_service = u"org.freedesktop.hostname1"_s;
const auto s_path = u"/org/freedesktop/hostname1"_s;
const auto s_properties = u"org.freedesktop.DBus.Properties"_s;
/** What Linux admits, dots included. */
constexpr qsizetype s_maxLength = 64;
/** The user may take as long as they want to type the password. */
constexpr int s_noTimeout = std::numeric_limits<int>::max();

QDBusMessage setter(const QString &method, const QString &value)
{
    auto message = QDBusMessage::createMethodCall(s_service, s_path, s_service, method);
    message.setInteractiveAuthorizationAllowed(true);
    // The second argument is the old way to say that the user can be asked for the password.
    message << value << true;
    return message;
}

QString describe(const QDBusError &error)
{
    // Also when the user closes the window that asks for the password.
    if (error.type() == QDBusError::AccessDenied || error.name() == "org.freedesktop.DBus.Error.InteractiveAuthorizationRequired"_L1) {
        return i18nc("@info", "The name has not changed: an administrator has to authorize it.");
    }
    return i18nc("@info %1 is what the system answered", "The name could not be changed: %1", error.message());
}
}

HostName::HostName(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_name(QSysInfo::machineHostName())
{
    m_bus.connect(s_service, s_path, s_properties, u"PropertiesChanged"_s, this, SLOT(propertiesChanged(QString, QVariantMap)));

    auto question = QDBusMessage::createMethodCall(s_service, s_path, s_properties, u"Get"_s);
    question << s_service << u"StaticHostname"_s;
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(question), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (!watcher->isError()) {
            m_canRename = true;
            Q_EMIT canRenameChanged();
        }
    });
}

QString HostName::name() const
{
    return m_name;
}

bool HostName::canRename() const
{
    return m_canRename;
}

bool HostName::isBusy() const
{
    return m_busy;
}

bool HostName::isValid(const QString &name)
{
    // Several labels, as in "computer.example.org", are rare but correct.
    static const auto label = u"[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?"_s;
    // With numbers alone it could be taken for an address.
    static const QRegularExpression expression(QRegularExpression::anchoredPattern(u"(?=.*[a-z])"_s + label + u"(\\."_s + label + u")*"_s),
                                               QRegularExpression::CaseInsensitiveOption);
    return name.size() <= s_maxLength && expression.match(name).hasMatch();
}

void HostName::rename(const QString &name)
{
    if (m_busy || !isValid(name)) {
        return;
    }
    setBusy(true);
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(setter(u"SetStaticHostname"_s, name), s_noTimeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, name] {
        watcher->deleteLater();
        const bool failed = watcher->isError();
        if (!failed) {
            setName(name);
            clearPrettyName();
        }
        setBusy(false);
        Q_EMIT finished(failed ? describe(watcher->error()) : QString());
    });
}

/**
 * The free-form name that a computer may also have, which Bluetooth shows, would still be the old
 * one. hostnamectl does the same, and the permission to change the other one is enough.
 */
void HostName::clearPrettyName()
{
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(setter(u"SetPrettyHostname"_s, {}), s_noTimeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher] {
        watcher->deleteLater();
        if (watcher->isError()) {
            qWarning().noquote() << "The pretty host name could not be cleared:" << watcher->error().message();
        }
    });
}

void HostName::propertiesChanged(const QString &interface, const QVariantMap &changed)
{
    // Whoever changed it, such as hostnamectl.
    if (const QString name = changed[u"Hostname"_s].toString(); interface == s_service && !name.isEmpty()) {
        setName(name);
    }
}

void HostName::setName(const QString &name)
{
    if (m_name != name) {
        m_name = name;
        Q_EMIT nameChanged();
    }
}

void HostName::setBusy(bool busy)
{
    if (m_busy != busy) {
        m_busy = busy;
        Q_EMIT busyChanged();
    }
}
