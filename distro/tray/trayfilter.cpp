#include "trayfilter.h"

namespace
{
// Plasma::Types::ItemStatus
enum Status { Unknown, Passive, Active, NeedsAttention, RequiresAttention, AcceptingInput, Hidden };
}

TrayFilter::TrayFilter(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    connect(this, &TrayFilter::changed, this, [this] {
        invalidate();
    });
    for (auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved}) {
        connect(this, signal, this, &TrayFilter::countChanged);
    }
    connect(this, &QAbstractItemModel::modelReset, this, &TrayFilter::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &TrayFilter::countChanged);
}

void TrayFilter::setSourceModel(QAbstractItemModel *model)
{
    QSortFilterProxyModel::setSourceModel(model);
    Q_EMIT countChanged();
}

void TrayFilter::setFrozen(bool frozen)
{
    if (frozen == m_frozen) {
        return;
    }
    // Before it takes effect: Qt may not have looked at the rows yet.
    m_still.clear();
    const int key = roleNames().key("itemId", -1);
    for (int row = 0; frozen && row < rowCount(); ++row) {
        m_still.insert(index(row, 0).data(key).toString());
    }
    m_frozen = frozen;
    if (!frozen) {
        invalidate();
    }
    Q_EMIT frozenChanged();
}

bool TrayFilter::shownByDefault(const QString &itemId)
{
    return itemId == u"org.kde.plasma.cameraindicator" || itemId == u"org.kde.plasma.keyboardlayout";
}

bool TrayFilter::isPinned(const QString &itemId, const QStringList &shown, const QStringList &hidden)
{
    return shown.contains(itemId) || (shownByDefault(itemId) && !hidden.contains(itemId));
}

QVariant TrayFilter::value(int row, const QModelIndex &parent, const QByteArray &role) const
{
    const int key = sourceModel()->roleNames().key(role, -1);
    return key < 0 ? QVariant() : sourceModel()->index(row, 0, parent).data(key);
}

bool TrayFilter::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    // Disabled by the user, or with nothing to say. The latter is only in `status` when every icon
    // is shown: Plasma then says that all of them are active.
    const int status = value(row, parent, "status").toInt();
    if (status == Hidden || value(row, parent, "effectiveStatus").toInt() == Hidden) {
        return false;
    }
    const bool ofPlasma = value(row, parent, "itemType").toString() == u"Plasmoid";
    if (m_group != Everything && ofPlasma != (m_group == System)) {
        return false;
    }
    const QString id = value(row, parent, "itemId").toString();
    if (m_frozen) {
        return m_still.contains(id);
    }
    const bool urgent = status == NeedsAttention || status == RequiresAttention;
    // What Plasma shows only at times, like the camera, has no place on the taskbar the rest of
    // the time, unless it was the user who asked for it.
    const bool pinned = m_shown.contains(id) || (isPinned(id, m_shown, m_hidden) && status != Passive);
    const bool onTaskbar = pinned || urgent || (m_showAll && status != Passive);
    // Behind the arrow there are applications. A widget of Plasma only joins them while it has
    // something to say, like a printer at work: the rest of the time, it is one more to look past.
    if (!onTaskbar && ofPlasma && status == Passive) {
        return false;
    }
    return onTaskbar == (m_place == Taskbar);
}

#include "moc_trayfilter.cpp"
