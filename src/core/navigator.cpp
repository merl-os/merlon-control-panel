#include "navigator.h"

#include "modulecatalog.h"

Navigator::Navigator(const ModuleCatalog *catalog, QObject *parent)
    : QObject(parent)
    , m_catalog(catalog)
{
}

QString Navigator::section() const
{
    return m_current.section;
}

QString Navigator::module() const
{
    return m_current.module;
}

bool Navigator::canGoBack() const
{
    return !m_history.isEmpty();
}

QString Navigator::query() const
{
    return m_query;
}

void Navigator::setQuery(const QString &query)
{
    if (m_query != query) {
        m_query = query;
        Q_EMIT queryChanged();
    }
}

void Navigator::setLeaveGuard(std::function<bool()> guard)
{
    m_leaveGuard = std::move(guard);
}

void Navigator::openHome()
{
    go({});
}

void Navigator::openSection(const QString &sectionId)
{
    // A page with a single card would only be in the way.
    go({sectionId, m_catalog->onlyModuleIn(sectionId)});
}

bool Navigator::openModule(const QString &moduleId)
{
    const Module *module = m_catalog->find(moduleId);
    if (!module) {
        return false;
    }
    go({module->section, module->id});
    return true;
}

void Navigator::back()
{
    // While searching, "back" closes the results and shows the page underneath.
    if (!m_query.isEmpty()) {
        setQuery({});
        return;
    }
    if (m_history.isEmpty() || !mayLeave()) {
        return;
    }
    m_current = m_history.takeLast();
    Q_EMIT locationChanged();
}

void Navigator::go(const Location &target)
{
    if (target != m_current) {
        if (!mayLeave()) {
            return;
        }
        m_history.append(m_current);
        m_current = target;
        Q_EMIT locationChanged();
    }
    setQuery({});
}

bool Navigator::mayLeave() const
{
    return m_current.module.isEmpty() || !m_leaveGuard || m_leaveGuard();
}
