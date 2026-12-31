#pragma once

#include "windows.h"

#include <QTimer>

#include <memory>
#include <vector>

class PlasmaWindow;
class PlasmaWindowManagement;

/** Those that KWin tells to the taskbar of Plasma. */
class PlasmaWindows : public Windows
{
    Q_OBJECT
public:
    explicit PlasmaWindows(QObject *parent = nullptr);
    ~PlasmaWindows() override;

    bool isAvailable() const override;
    QList<Window> list() const override;
    void close(const QString &id) override;
    void activate(const QString &id) override;

private:
    PlasmaWindow *find(const QString &id) const;

    std::unique_ptr<PlasmaWindowManagement> m_management;
    std::vector<std::unique_ptr<PlasmaWindow>> m_windows;
    QTimer m_delay;
};
