#include "traylist.h"

TrayList::TrayList(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    sort(0);
}

bool TrayList::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const int type = roleNames().key("itemType", -1);
    const bool leftIsOfPlasma = left.data(type).toString() == QLatin1String("Plasmoid");
    const bool rightIsOfPlasma = right.data(type).toString() == QLatin1String("Plasmoid");
    if (leftIsOfPlasma != rightIsOfPlasma) {
        return rightIsOfPlasma;
    }
    return left.data(Qt::DisplayRole).toString().localeAwareCompare(right.data(Qt::DisplayRole).toString()) < 0;
}
