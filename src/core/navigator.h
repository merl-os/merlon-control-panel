#pragma once

#include <QList>
#include <QObject>
#include <QStringList>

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
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY canGoBackChanged)
    /** Titles of the pages open inside the module, after its first one. */
    Q_PROPERTY(QStringList subpages READ subpages NOTIFY subpagesChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
public:
    explicit Navigator(const ModuleCatalog *catalog, QObject *parent = nullptr);

    QString section() const;
    QString module() const;
    bool canGoBack() const;

    QStringList subpages() const;
    /** Subpages belong to the module: it reports them here, and moves when asked to. */
    void setSubpages(const QStringList &titles);

    QString query() const;
    void setQuery(const QString &query);

    /** Asked before leaving an open module; returning false cancels the navigation. */
    void setLeaveGuard(std::function<bool()> guard);

    Q_INVOKABLE void openHome();
    Q_INVOKABLE void openSection(const QString &sectionId);
    Q_INVOKABLE bool openModule(const QString &moduleId);
    /** Goes back inside the module until @p depth subpages are left; 0 is its first page. */
    Q_INVOKABLE void openSubpage(int depth);
    Q_INVOKABLE void back();

Q_SIGNALS:
    void locationChanged();
    void queryChanged();
    void canGoBackChanged();
    void subpagesChanged();
    void subpageRequested(int depth);

private:
    struct Location {
        QString section;
        QString module;
        bool operator==(const Location &) const = default;
    };

    void go(const Location &target);
    void setLocation(const Location &location);
    bool mayLeave() const;

    const ModuleCatalog *const m_catalog;
    std::function<bool()> m_leaveGuard;
    Location m_current;
    QList<Location> m_history;
    QStringList m_subpages;
    QString m_query;
};
