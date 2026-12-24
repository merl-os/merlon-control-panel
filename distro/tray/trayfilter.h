#pragma once

#include <QSet>
#include <QSortFilterProxyModel>
#include <QStringList>

/** Which icons of the tray are on the taskbar, and which ones in the popup of the arrow. */
class TrayFilter : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(Place place MEMBER m_place NOTIFY changed)
    Q_PROPERTY(Group group MEMBER m_group NOTIFY changed)
    /** What the user wants on the taskbar, and what they took out of it. */
    Q_PROPERTY(QStringList shownItems MEMBER m_shown NOTIFY changed)
    Q_PROPERTY(QStringList hiddenItems MEMBER m_hidden NOTIFY changed)
    /** Everything that is running stays on the taskbar, as in the tray of Plasma. */
    Q_PROPERTY(bool showAll MEMBER m_showAll NOTIFY changed)
    /** While the popup is open nothing moves: it would do it under the pointer. */
    Q_PROPERTY(bool frozen READ isFrozen WRITE setFrozen NOTIFY frozenChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Place { Taskbar, Popup };
    Q_ENUM(Place)
    enum Group { Everything, Applications, System };
    Q_ENUM(Group)

    explicit TrayFilter(QObject *parent = nullptr);

    int count() const { return rowCount(); }
    bool isFrozen() const { return m_frozen; }
    void setFrozen(bool frozen);
    void setSourceModel(QAbstractItemModel *model) override;

    /** Shown unless told otherwise: what the user has to see when it happens. */
    static bool shownByDefault(const QString &itemId);
    static bool isPinned(const QString &itemId, const QStringList &shown, const QStringList &hidden);

Q_SIGNALS:
    void changed();
    void frozenChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

private:
    QVariant value(int row, const QModelIndex &parent, const QByteArray &role) const;

    Place m_place = Taskbar;
    Group m_group = Everything;
    QStringList m_shown;
    QStringList m_hidden;
    bool m_showAll = false;
    bool m_frozen = false;
    /** What was here when it froze. */
    QSet<QString> m_still;
};
