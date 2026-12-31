#include "modulecatalog.h"

#include "sections.h"

#include <KAuthorized>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KJsonUtils>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
constexpr std::array s_namespaces{
    "plasma/kcms/systemsettings"_L1,
    "plasma/kcms/systemsettings_qwidgets"_L1,
    // The rest are not in System Settings, but in the Info Center and in each application.
    "plasma/kcms"_L1,
    "plasma/kcms/kinfocenter"_L1,
    "plasma/kcms/desktop"_L1,
    "dolphin/kcms"_L1,
};
/** Installed next to plugins of other kinds, outside any namespace. */
constexpr auto s_trashModule = "kcm_trash"_L1;

/** Lower case and without accents, so that "energia" finds "Energía". */
QString folded(const QString &text)
{
    QString result;
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    result.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        if (c.category() != QChar::Mark_NonSpacing) {
            result.append(c.toCaseFolded());
        }
    }
    return result;
}

/** Whether Discover starts with the session to look for updates. An account can turn it off with a file of its own. */
bool discoverNotifies()
{
    const QString file = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, u"autostart/org.kde.discover.notifier.desktop"_s);
    return !file.isEmpty() && !KDesktopFile(file).desktopGroup().readEntry("Hidden", false);
}

QVariantMap toMap(const Module &module)
{
    return {
        {u"id"_s, module.id},
        {u"name"_s, module.name},
        {u"icon"_s, module.icon},
        {u"glyph"_s, module.glyph},
        {u"description"_s, module.description},
        {u"section"_s, module.section},
        {u"isSection"_s, false},
    };
}

QVariantMap toMap(const Section &section)
{
    return {
        {u"id"_s, QString::fromLatin1(section.id)},
        {u"name"_s, section.name.toString()},
        {u"glyph"_s, QString::fromLatin1(section.glyph)},
        {u"description"_s, section.description.isEmpty() ? QString() : section.description.toString()},
        {u"section"_s, QString::fromLatin1(section.parent)},
        {u"isSection"_s, true},
    };
}
}

std::optional<Module> Module::fromMetaData(const KPluginMetaData &metaData, const QString &platform)
{
    const QStringList formFactors = metaData.formFactors();
    if (!formFactors.isEmpty() && !formFactors.contains("desktop"_L1)) {
        return std::nullopt;
    }
    const QStringList platforms = metaData.value(u"X-KDE-OnlyShowOnQtPlatforms", QStringList());
    if (!platforms.isEmpty() && !platforms.contains(platform)) {
        return std::nullopt;
    }
    // System Settings' own home page: ours replaces it.
    if (metaData.pluginId() == "kcm_landingpage"_L1) {
        return std::nullopt;
    }

    const bool informative = !metaData.value(u"X-KDE-KInfoCenter-Category", QString()).isEmpty();
    const QString category = informative ? u"kinfocenter"_s : metaData.value(u"X-KDE-System-Settings-Parent-Category", QString());
    const auto placement = Sections::place(metaData.pluginId(), category, metaData.value(u"X-KDE-Weight", 100));

    // Whoever comes from Plasma can still search for the names it uses.
    const Sections::Naming *naming = Sections::naming(metaData.pluginId());
    QString keywords = KJsonUtils::readTranslatedString(metaData.rawData(), u"X-KDE-Keywords"_s);
    if (naming) {
        keywords += u'\n' + metaData.name() + u'\n' + metaData.description();
    }

    return Module{
        .id = metaData.pluginId(),
        .name = naming ? naming->name.toString() : metaData.name(),
        .description = naming ? naming->description.toString() : metaData.description(),
        .icon = metaData.iconName(),
        .glyph = placement.glyph,
        .keywords = keywords,
        .section = placement.section,
        .order = placement.order,
        .known = placement.known,
        .informative = informative,
        .metaData = metaData,
    };
}

ModuleCatalog::ModuleCatalog(QList<Module> modules, QObject *parent)
    : QObject(parent)
    , m_modules(std::move(modules))
{
    std::ranges::stable_sort(m_modules, {}, &Module::order);
}

QList<Module> ModuleCatalog::discover(const QString &platform)
{
    QList<Module> result;
    QSet<QString> seen;
    const auto add = [&](const KPluginMetaData &metaData) {
        // Kiosk restrictions set by the administrator.
        if (!metaData.isValid() || seen.contains(metaData.pluginId()) || !KAuthorized::authorizeControlModule(metaData.pluginId())) {
            return;
        }
        if (auto module = Module::fromMetaData(metaData, platform)) {
            seen.insert(module->id);
            result.append(*std::move(module));
        }
    };
    for (const QLatin1StringView pluginNamespace : s_namespaces) {
        const auto plugins = KPluginMetaData::findPlugins(pluginNamespace);
        std::ranges::for_each(plugins, add);
    }
    add(KPluginMetaData(s_trashModule));
    // It only says what the notifier of Discover does, and without it nothing would listen.
    const auto options = std::ranges::find(result, u"kcm_updates"_s, &Module::id);
    if (options != result.end()) {
        options->relevant = discoverNotifies();
    }
    return result;
}

const QList<Module> &ModuleCatalog::modules() const
{
    return m_modules;
}

const Module *ModuleCatalog::find(const QString &moduleId) const
{
    const auto it = std::ranges::find(m_modules, moduleId, &Module::id);
    return it == m_modules.end() ? nullptr : &*it;
}

bool ModuleCatalog::isUsed(const Section &section) const
{
    return section.ownContent || std::ranges::any_of(m_modules, [&section](const Module &module) {
               const Section *own = module.relevant ? Sections::find(module.section) : nullptr;
               return own == &section || (own && own->parent && qstrcmp(own->parent, section.id) == 0);
           });
}

void ModuleCatalog::setRelevant(const QString &moduleId, bool relevant)
{
    const auto it = std::ranges::find(m_modules, moduleId, &Module::id);
    if (it != m_modules.end() && it->relevant != relevant) {
        it->relevant = relevant;
        ++m_revision;
        Q_EMIT changed();
    }
}

int ModuleCatalog::revision() const
{
    return m_revision;
}

/** Without a parent, the sections of the sidebar. */
QVariantList ModuleCatalog::subsections(const char *parent) const
{
    QVariantList result;
    for (const Section &section : Sections::all()) {
        if (qstrcmp(section.parent, parent) == 0 && isUsed(section)) {
            result.append(toMap(section));
        }
    }
    return result;
}

QVariantList ModuleCatalog::sections() const
{
    return subsections(nullptr);
}

QVariantList ModuleCatalog::path(const QString &sectionId) const
{
    QVariantList result;
    for (const Section *section = Sections::find(sectionId); section; section = Sections::find(QString::fromLatin1(section->parent))) {
        result.prepend(toMap(*section));
    }
    return result;
}

QVariantMap ModuleCatalog::section(const QString &sectionId) const
{
    const Section *section = Sections::find(sectionId);
    return section ? toMap(*section) : QVariantMap();
}

QVariantMap ModuleCatalog::module(const QString &moduleId) const
{
    const Module *module = find(moduleId);
    return module ? toMap(*module) : QVariantMap();
}

QVariantList ModuleCatalog::entriesIn(const QString &sectionId) const
{
    QVariantList result;
    for (const Module &module : m_modules) {
        if (module.relevant && module.section == sectionId) {
            result.append(toMap(module));
        }
    }
    const Section *section = Sections::find(sectionId);
    return section ? result + subsections(section->id) : result;
}

QString ModuleCatalog::onlyModuleIn(const QString &sectionId) const
{
    const QVariantList entries = entriesIn(sectionId);
    const Section *section = Sections::find(sectionId);
    if (entries.size() != 1 || (section && section->ownContent)) {
        return {};
    }
    const QVariantMap entry = entries.first().toMap();
    return entry[u"isSection"_s].toBool() ? QString() : entry[u"id"_s].toString();
}

QVariantList ModuleCatalog::recommended() const
{
    QVariantList result;
    for (const char *id : Sections::recommended()) {
        if (const Module *module = find(QString::fromLatin1(id)); module && module->relevant) {
            result.append(toMap(*module));
        } else if (const Section *section = Sections::find(QString::fromLatin1(id))) {
            result.append(toMap(*section));
        }
    }
    return result;
}

QVariantList ModuleCatalog::search(const QString &query) const
{
    const QStringList words = folded(query).split(u' ', Qt::SkipEmptyParts);
    if (words.isEmpty()) {
        return {};
    }

    // Best match first: name starts with it, name contains it, found elsewhere.
    std::array<QVariantList, 3> ranked;
    const auto consider = [&words, &ranked](const QVariantMap &entry, const QString &keywords) {
        const QString name = folded(entry[u"name"_s].toString());
        const QString everything = name + u'\n' + folded(entry[u"description"_s].toString()) + u'\n' + folded(keywords);
        const auto allIn = [&words](const QString &text) {
            return std::ranges::all_of(words, [&text](const QString &word) {
                return text.contains(word);
            });
        };
        if (!allIn(everything)) {
            return;
        }
        const int rank = name.startsWith(words.first()) && allIn(name) ? 0 : allIn(name) ? 1 : 2;
        ranked[rank].append(entry);
    };
    // Those of the sidebar are already in sight.
    for (const Section &section : Sections::all()) {
        if (section.parent && isUsed(section)) {
            consider(toMap(section), section.keywords.isEmpty() ? QString() : section.keywords.toString());
        }
    }
    for (const Module &module : m_modules) {
        if (module.relevant) {
            consider(toMap(module), module.keywords);
        }
    }
    return ranked[0] + ranked[1] + ranked[2];
}
