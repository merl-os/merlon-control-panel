#pragma once

#include <QObject>
#include <QStringList>

class ModuleCatalog;

/**
 * Takes modules for hardware that is not there, such as a touchpad, out of the pages, and puts
 * them back if it is plugged in. The modules themselves say it, but they have to be loaded to
 * ask them, so it is done little by little once the window is on screen.
 */
class HardwareWatcher : public QObject
{
    Q_OBJECT
public:
    explicit HardwareWatcher(ModuleCatalog *catalog, QObject *parent = nullptr);

private:
    void askNext();

    ModuleCatalog *const m_catalog;
    QStringList m_pending;
};
