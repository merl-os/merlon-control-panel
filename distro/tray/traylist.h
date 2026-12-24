#pragma once

#include <QSortFilterProxyModel>

/** All the icons, to choose from: those of the applications first, and by name. */
class TrayList : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit TrayList(QObject *parent = nullptr);

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
};
