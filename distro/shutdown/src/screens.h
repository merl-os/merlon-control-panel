#pragma once

#include <QObject>
#include <QQmlEngine>

#include <memory>
#include <vector>

class QQuickView;
class QScreen;
class Shutdown;

/** What is seen of Shutdown: the list over every screen, or the bar while an application is used. */
class Screens : public QObject
{
    Q_OBJECT
public:
    explicit Screens(Shutdown *shutdown, QObject *parent = nullptr);
    ~Screens() override;

private:
    void show();
    bool add(const QString &page, QScreen *screen, bool main);

    Shutdown *const m_shutdown;
    QQmlEngine m_engine; ///< made with the first page: most times there is nothing to show
    std::vector<std::unique_ptr<QQuickView>> m_views;
    int m_view = 0;
};
