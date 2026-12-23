#pragma once

#include <KPluginMetaData>
#include <QObject>
#include <QVariantList>

#include <optional>

/** A Plasma settings module (KCM) already placed in one of our sections. */
struct Module {
    QString id;
    QString name;
    QString description;
    QString icon;
    QString keywords;
    QString section;
    int order = 0;
    bool known = false;
    bool widgetBased = false; ///< QtWidgets module instead of QML
    KPluginMetaData metaData;

    /** Empty when the module should not be offered on a desktop with this QPA platform. */
    static std::optional<Module> fromMetaData(const KPluginMetaData &metaData, const QString &platform);
};

/** Every settings module installed on the system, organised in sections. */
class ModuleCatalog : public QObject
{
    Q_OBJECT
public:
    explicit ModuleCatalog(QList<Module> modules, QObject *parent = nullptr);

    static QList<Module> discover(const QString &platform);

    const QList<Module> &modules() const;
    const Module *find(const QString &moduleId) const;

    // For QML. Modules and sections are maps with: id, name, icon, description, section.
    Q_INVOKABLE QVariantList sections() const;
    Q_INVOKABLE QVariantMap section(const QString &sectionId) const;
    Q_INVOKABLE QVariantMap module(const QString &moduleId) const;
    Q_INVOKABLE QVariantList modulesIn(const QString &sectionId) const;
    Q_INVOKABLE QVariantList recommended() const;
    Q_INVOKABLE QVariantList search(const QString &query) const;

private:
    QList<Module> m_modules;
};
