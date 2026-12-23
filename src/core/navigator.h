#pragma once

#include <QList>
#include <QObject>

#include <functional>

class ModuleCatalog;

/**
 * Single source of truth for what the window is showing. The QML views and the
 * main window only react to it, they never change pages on their own.
 *
 * Both section and module empty means the home page.
 */
class Navigator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString section READ section NOTIFY locationChanged)
    Q_PROPERTY(QString module READ module NOTIFY locationChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY locationChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
public:
    explicit Navigator(const ModuleCatalog *catalog, QObject *parent = nullptr);

    QString section() const;
    QString module() const;
    bool canGoBack() const;

    QString query() const;
    void setQuery(const QString &query);

    /** Asked before leaving an open module; returning false cancels the navigation. */
    void setLeaveGuard(std::function<bool()> guard);

    Q_INVOKABLE void openHome();
    Q_INVOKABLE void openSection(const QString &sectionId);
    Q_INVOKABLE bool openModule(const QString &moduleId);
    Q_INVOKABLE void back();

Q_SIGNALS:
    void locationChanged();
    void queryChanged();

private:
    struct Location {
        QString section;
        QString module;
        bool operator==(const Location &) const = default;
    };

    void go(const Location &target);
    bool mayLeave() const;

    const ModuleCatalog *const m_catalog;
    std::function<bool()> m_leaveGuard;
    Location m_current;
    QList<Location> m_history;
    QString m_query;
};
