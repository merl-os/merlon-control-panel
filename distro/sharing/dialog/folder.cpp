#include "folder.h"

#include <KLocalizedString>
#include <QClipboard>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QUrl>

using namespace Qt::StringLiterals;

extern void qml_register_types_org_plasmacenter_sharing();

namespace
{
const auto s_service = u"org.plasmacenter.Sharing"_s;
const auto s_object = u"/org/plasmacenter/Sharing"_s;

QDBusMessage call(const QString &method, const QVariantList &arguments = {})
{
    auto message = QDBusMessage::createMethodCall(s_service, s_object, s_service, method);
    message.setArguments(arguments);
    message.setInteractiveAuthorizationAllowed(true);
    return message;
}

QString explain(const QString &code)
{
    if (code == "Denied"_L1) {
        return i18nc("@info", "Nothing has changed: the permission of an administrator is needed.");
    }
    if (code == "Name.taken"_L1) {
        return i18nc("@info", "There is already another shared folder with that name.");
    }
    if (code == "Name.reserved"_L1) {
        return i18nc("@info", "That name is reserved. Choose another one.");
    }
    if (code == "Samba"_L1) {
        return i18nc("@info", "The folder is ready, but the service that shares it does not start.");
    }
    if (code == "Network"_L1) {
        return i18nc("@info", "This computer is no longer connected to that network.");
    }
    if (code == "Router"_L1) {
        return i18nc("@info", "The router of that network does not answer yet, so it cannot be told from others. Try again in a moment.");
    }
    return i18nc("@info", "The folder could not be shared: %1", code);
}
}

QString Folder::s_path;

Folder::Folder(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<QMap<QString, QString>>();
    if (!s_path.isEmpty()) {
        QDBusConnection::systemBus().connect(s_service, s_object, s_service, u"Changed"_s, this, SLOT(refresh()));
        refresh();
    }
}

void Folder::registerTypes()
{
    qml_register_types_org_plasmacenter_sharing();
}

void Folder::open(const QString &path)
{
    s_path = path;
}

Folder *Folder::create(QQmlEngine *, QJSEngine *)
{
    return new Folder;
}

void Folder::setInfo(const QJsonObject &info)
{
    m_info = info;
    Q_EMIT changed();
}

void Folder::refresh()
{
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call(u"Info"_s, {s_path})), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<QString> reply = *watcher;
        if (reply.isError()) {
            m_error = i18nc("@info", "The service that shares the folders does not answer: %1", reply.error().message());
            Q_EMIT changed();
        } else {
            setInfo(QJsonDocument::fromJson(reply.value().toUtf8()).object());
        }
    });
}

void Folder::ask(const QString &method, const QVariantList &arguments, void (Folder::*done)())
{
    m_busy = true;
    m_error.clear();
    Q_EMIT changed();
    // Somebody may have to type a password first.
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call(method, arguments), 6 * 60 * 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, done] {
        watcher->deleteLater();
        m_busy = false;
        if (watcher->isError()) {
            const QString prefix = s_service + ".Error."_L1;
            const QString name = watcher->error().name();
            m_error = explain(name.startsWith(prefix) ? name.sliced(prefix.size()) : watcher->error().message());
        }
        refresh();
        Q_EMIT changed();
        if (!watcher->isError() && done) {
            Q_EMIT(this->*done)();
        }
    });
}

bool Folder::isLoaded() const
{
    return !m_info.isEmpty();
}

bool Folder::isBusy() const
{
    return m_busy;
}

QString Folder::error() const
{
    return m_error;
}

QString Folder::refusal() const
{
    const QString code = m_info[u"refusal"_s].toString();
    if (code.isEmpty()) {
        return {};
    }
    if (code == "home"_L1) {
        return i18nc("@info",
                     "Your whole personal folder cannot be shared: your passwords and the settings of your apps are inside. Share one of its folders.");
    }
    if (code == "hidden"_L1) {
        return i18nc("@info", "Hidden folders cannot be shared: they are where apps keep passwords and settings.");
    }
    if (code == "characters"_L1) {
        return i18nc("@info", "The path of this folder has characters that cannot be shared: %, \", \\ or a space at the end. Rename it first.");
    }
    if (code == "missing"_L1) {
        return i18nc("@info", "This folder does not exist any more, or you cannot open it.");
    }
    return i18nc("@info", "The folders of the system cannot be shared, only those of the people and those of other drives.");
}

QString Folder::title() const
{
    return QFileInfo(path()).fileName();
}

QString Folder::path() const
{
    const QString path = m_info[u"path"_s].toString();
    return path.isEmpty() ? s_path : path;
}

bool Folder::isShared() const
{
    return !m_info[u"share"_s].toObject().isEmpty();
}

QString Folder::name() const
{
    return isShared() ? m_info[u"share"_s][u"name"_s].toString() : m_info[u"suggestedName"_s].toString();
}

QString Folder::windowsAddress() const
{
    return uR"(\\%1\%2)"_s.arg(m_info[u"computer"_s].toString().toUpper(), name());
}

QString Folder::address() const
{
    QUrl url;
    url.setScheme(u"smb"_s);
    url.setHost(m_info[u"computer"_s].toString() + ".local"_L1);
    url.setPath(u'/' + name());
    return url.toString(QUrl::FullyEncoded);
}

QVariantMap Folder::access() const
{
    return m_info[u"share"_s][u"access"_s].toObject().toVariantMap();
}

QVariantList Folder::people() const
{
    return m_info[u"people"_s].toArray().toVariantList();
}

QVariantList Folder::groups() const
{
    return m_info[u"groups"_s].toArray().toVariantList();
}

QVariantList Folder::networks() const
{
    return m_info[u"networks"_s].toArray().toVariantList();
}

QString Folder::nameProblem(const QString &name) const
{
    if (name.trimmed().isEmpty()) {
        return i18nc("@info", "Write the name that the other computers will see.");
    }
    static const QRegularExpression special(uR"([%<>*?|/\\+=;:",\[\]#$[:cntrl:]])"_s);
    if (name.contains(special)) {
        return i18nc("@info", "The name cannot have any of these characters: %1", uR"(% < > * ? | / \ + = ; : " , [ ] # $)"_s);
    }
    return {};
}

void Folder::share(const QString &name, const QVariantMap &access)
{
    // The password that is about to be typed to allow it is also the one to open the folder.
    QDBusConnection::systemBus().call(call(u"Prepare"_s), QDBus::Block, 5000);
    QMap<QString, QString> accounts;
    for (const auto &[account, what] : access.asKeyValueRange()) {
        accounts[account] = what.toString();
    }
    ask(u"Share"_s, {s_path, name.trimmed(), QVariant::fromValue(accounts)}, &Folder::saved);
}

void Folder::unshare()
{
    ask(u"Unshare"_s, {s_path}, &Folder::removed);
}

void Folder::allowNetwork(const QString &id, bool allowed)
{
    ask(u"AllowNetwork"_s, {id, allowed}, nullptr);
}

void Folder::copy(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}
