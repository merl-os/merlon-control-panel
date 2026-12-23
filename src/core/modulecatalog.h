#pragma once

#include <KPluginMetaData>
#include <QObject>
#include <QVariantList>

#include <optional>

struct Section;

/** A Plasma settings module (KCM) already placed in one of our sections. */
struct Module {
    QString id;
    QString name;
    QString description;
    QString icon; ///< from the icon theme, for the modules without a glyph
    QString glyph; ///< name of our own icon
    QString keywords;
    QString section;
    int order = 0;
    bool known = false;
    bool relevant = true; ///< false when it is for hardware that is not there
    bool informative = false; ///< from the Info Center: there is nothing to change in it
    KPluginMetaData metaData;

    /** Empty when the module should not be offered on a desktop with this QPA platform. */
    static std::optional<Module> fromMetaData(const KPluginMetaData &metaData, const QString &platform);
};

/** Every settings module installed on the system, organised in sections. */
class ModuleCatalog : public QObject
{
    Q_OBJECT
    /** Goes up whenever the lists below may have changed, so that QML asks for them again. */
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    explicit ModuleCatalog(QList<Module> modules, QObject *parent = nullptr);

    static QList<Module> discover(const QString &platform);

    const QList<Module> &modules() const;
    const Module *find(const QString &moduleId) const;

    /** Modules that are not relevant are not listed, but can still be opened by their id. */
    void setRelevant(const QString &moduleId, bool relevant);
    int revision() const;

    // For QML. Modules and sections are maps with: id, name, icon, glyph, description, section
    // (the one they are in, if any) and isSection.
    /** Entries of the sidebar. */
    Q_INVOKABLE QVariantList sections() const;
    Q_INVOKABLE QVariantMap section(const QString &sectionId) const;
    /** The sections to go through to reach this one, which is the last. */
    Q_INVOKABLE QVariantList path(const QString &sectionId) const;
    Q_INVOKABLE QVariantMap module(const QString &moduleId) const;
    /** Modules of a section and, after them, the sections inside it. */
    Q_INVOKABLE QVariantList entriesIn(const QString &sectionId) const;
    /** Id of the module that is the only thing in a section, if so. */
    Q_INVOKABLE QString onlyModuleIn(const QString &sectionId) const;
    Q_INVOKABLE QVariantList recommended() const;
    Q_INVOKABLE QVariantList search(const QString &query) const;

Q_SIGNALS:
    void changed();

private:
    bool isUsed(const Section &section) const;
    QVariantList subsections(const char *parent) const;

    QList<Module> m_modules;
    int m_revision = 0;
};
