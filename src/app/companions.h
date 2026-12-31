#pragma once

#include <QObject>
#include <QUrl>

/** The other applications of this desktop, which may not be installed. */
namespace Companions
{
/** Whether @p desktopFile is there, whoever has installed it, and opens the addresses that start with @p scheme. */
bool opens(const QString &desktopFile, const QString &scheme);
}

/** The store that goes with this application, which updates the Flatpak applications where it is installed. */
class Store : public QObject
{
    Q_OBJECT
    /** Its page with the installed applications and their updates; empty if it is not installed. */
    Q_PROPERTY(QUrl library READ library CONSTANT)
public:
    explicit Store(QObject *parent = nullptr);

    QUrl library() const;

private:
    const bool m_installed;
};
