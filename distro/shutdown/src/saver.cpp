#include "saver.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QTimer>
#include <QXmlStreamReader>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
constexpr int s_timeout = 700; // of each question: one that is frozen does not answer
constexpr auto s_interface = "org.kde.KMainWindow"_L1;

/** Calls and gives the answer, or an invalid one if it fails. */
template<typename Function>
void ask(QObject *context, const QDBusConnection &bus, const QDBusMessage &call, Function answer)
{
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(call, s_timeout), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, answer] {
        watcher->deleteLater();
        const QDBusMessage reply = watcher->reply();
        answer(reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0) : QVariant());
    });
}

QDBusMessage toBus(const QString &method, const QVariantList &arguments = {})
{
    auto call = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/org/freedesktop/DBus"_s, u"org.freedesktop.DBus"_s, method);
    call.setArguments(arguments);
    return call;
}

/** From inside a Flatpak, the bus only sees the proxy that is between them. */
bool isFlatpakProxy(qint64 pid)
{
    QFile name(u"/proc/%1/comm"_s.arg(pid));
    return name.open(QFile::ReadOnly) && name.readAll().startsWith("xdg-dbus-proxy");
}
}

/** Goes on until nothing is waiting for an answer. */
struct Saver::Search {
    Places found;
    std::function<void(const Places &)> answer;
    ~Search()
    {
        answer(found);
    }
};

Saver::Saver(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
}

void Saver::unsaved(qint64 pid, const QString &application, const std::function<void(const Places &)> &answer)
{
    auto search = std::make_shared<Search>();
    search->answer = answer;
    if (application.isEmpty()) {
        return;
    }
    ask(this, m_bus, toBus(u"ListNames"_s), [this, search, pid, application](const QVariant &names) {
        for (const QString &name : names.toStringList()) {
            // One for each process, with its number, or one for all.
            if (name != application && !name.startsWith(application + '-'_L1)) {
                continue;
            }
            ask(this, m_bus, toBus(u"GetConnectionUnixProcessID"_s, {name}), [this, search, pid, name](const QVariant &owner) {
                if (owner.toLongLong() == pid || isFlatpakProxy(owner.toLongLong())) {
                    this->search(search, name, u"/"_s, 0);
                }
            });
        }
    });
}

void Saver::search(const std::shared_ptr<Search> &search, const QString &service, const QString &path, int depth)
{
    const auto call = QDBusMessage::createMethodCall(service, path, u"org.freedesktop.DBus.Introspectable"_s, u"Introspect"_s);
    ask(this, m_bus, call, [this, search, service, path, depth](const QVariant &description) {
        QXmlStreamReader xml(description.toString());
        QStringList children;
        bool isWindow = false;
        while (!xml.atEnd()) {
            if (!xml.readNextStartElement()) {
                continue;
            }
            const auto name = xml.attributes().value("name"_L1);
            if (xml.name() == "node"_L1 && !name.isEmpty()) {
                children << name.toString();
            } else if (xml.name() == "interface"_L1 && name == s_interface) {
                isWindow = true;
            }
        }
        if (isWindow) {
            const Place place{service, path};
            modified(place, [search, place](bool modified) {
                if (modified) {
                    search->found << place;
                }
            });
        } else if (depth < 2) { // they are in /<application>/<window>
            for (const QString &child : std::as_const(children)) {
                if (child != "org"_L1 && child != "MainApplication"_L1 && child != "StatusNotifierItem"_L1) {
                    this->search(search, service, (depth ? path + '/'_L1 : path) + child, depth + 1);
                }
            }
        }
    });
}

void Saver::modified(const Place &place, const std::function<void(bool)> &answer)
{
    auto call = QDBusMessage::createMethodCall(place.service, place.path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    call << u"org.qtproject.Qt.QWidget"_s << u"windowModified"_s;
    ask(this, m_bus, call, [answer](const QVariant &value) {
        answer(value.value<QDBusVariant>().variant().toBool());
    });
}

void Saver::save(const Places &places, const std::function<void(bool)> &answer)
{
    for (const Place &place : places) {
        const auto list = QDBusMessage::createMethodCall(place.service, place.path, s_interface, u"actions"_s);
        ask(this, m_bus, list, [this, place](const QVariant &actions) {
            // Where there are several documents, all of them.
            const QString all = u"file_save_all"_s;
            auto call = QDBusMessage::createMethodCall(place.service, place.path, s_interface, u"activateAction"_s);
            call << (actions.toStringList().contains(all) ? all : u"file_save"_s);
            // It does not answer until the user does, if it has to ask for a name.
            m_bus.call(call, QDBus::NoBlock);
        });
    }
    waitUntilSaved(places, 20, answer);
}

void Saver::waitUntilSaved(const Places &places, int tries, const std::function<void(bool)> &answer)
{
    QTimer::singleShot(250ms, this, [this, places, tries, answer] {
        struct Round {
            bool left = false;
            std::function<void(bool)> then;
            ~Round()
            {
                then(left);
            }
        };
        auto round = std::make_shared<Round>();
        round->then = [this, places, tries, answer](bool left) {
            if (!left || tries <= 1) {
                answer(!left);
            } else {
                waitUntilSaved(places, tries - 1, answer);
            }
        };
        for (const Place &place : places) {
            modified(place, [round](bool modified) {
                round->left |= modified;
            });
        }
    });
}
