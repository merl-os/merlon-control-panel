#include "inhibitors.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Inhibitors::Inhibitors(const QDBusConnection &system, QObject *parent)
    : QAbstractListModel(parent)
    , m_bus(system)
{
    m_timer.setInterval(1500ms);
    connect(&m_timer, &QTimer::timeout, this, &Inhibitors::look);
}

int Inhibitors::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

int Inhibitors::count() const
{
    return int(m_list.size());
}

QHash<int, QByteArray> Inhibitors::roleNames() const
{
    return {{WhoRole, "who"}, {WhyRole, "why"}};
}

QVariant Inhibitors::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    return role == WhoRole ? m_list[index.row()].who : role == WhyRole ? m_list[index.row()].why : QVariant();
}

void Inhibitors::begin()
{
    m_known = false;
    m_timer.start();
    look();
}

void Inhibitors::stop()
{
    m_timer.stop();
}

bool Inhibitors::isKnown() const
{
    return m_known;
}

void Inhibitors::look()
{
    const auto call =
        QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"ListInhibitors"_s);
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, 3000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        QList<Inhibitor> list;
        const QVariant answer = watcher->reply().arguments().value(0);
        if (watcher->reply().type() == QDBusMessage::ReplyMessage && answer.canConvert<QDBusArgument>()) {
            const auto argument = answer.value<QDBusArgument>();
            argument.beginArray();
            while (!argument.atEnd()) {
                QString what, who, why, mode;
                uint user = 0, process = 0;
                argument.beginStructure();
                argument >> what >> who >> why >> mode >> user >> process;
                argument.endStructure();
                // Those that only delay it have a few seconds of their own, which systemd counts.
                if (mode == "block"_L1 && what.split(':'_L1).contains("shutdown"_L1) && !list.contains({who, why})) {
                    list << Inhibitor{who, why};
                }
            }
            argument.endArray();
        }
        m_known = true;
        if (list != m_list) {
            const bool counts = list.size() != m_list.size();
            beginResetModel();
            m_list = list;
            endResetModel();
            if (counts) {
                Q_EMIT countChanged();
            }
        }
        Q_EMIT read();
    });
}
