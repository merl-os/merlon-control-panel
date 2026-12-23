#include "modulecatalog.h"

#include "sections.h"

#include <KAuthorized>
#include <KJsonUtils>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
constexpr auto s_qmlNamespace = "plasma/kcms/systemsettings"_L1;
constexpr auto s_widgetsNamespace = "plasma/kcms/systemsettings_qwidgets"_L1;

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

QVariantMap toMap(const Module &module)
{
    return {
        {u"id"_s, module.id},
        {u"name"_s, module.name},
        {u"icon"_s, module.icon},
        {u"description"_s, module.description},
        {u"section"_s, module.section},
    };
}

QVariantMap toMap(const Section &section)
{
    return {
        {u"id"_s, QString::fromLatin1(section.id)},
        {u"name"_s, section.name.toString()},
        {u"icon"_s, QString::fromLatin1(section.icon)},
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

    const auto placement =
        Sections::place(metaData.pluginId(), metaData.value(u"X-KDE-System-Settings-Parent-Category", QString()), metaData.value(u"X-KDE-Weight", 100));

    return Module{
        .id = metaData.pluginId(),
        .name = metaData.name(),
        .description = metaData.description(),
        .icon = metaData.iconName(),
        .keywords = KJsonUtils::readTranslatedString(metaData.rawData(), u"X-KDE-Keywords"_s),
        .section = placement.section,
        .order = placement.order,
        .known = placement.known,
        .widgetBased = metaData.fileName().contains("/systemsettings_qwidgets/"_L1),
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
    for (const auto &pluginNamespace : {s_qmlNamespace, s_widgetsNamespace}) {
        const auto plugins = KPluginMetaData::findPlugins(pluginNamespace);
        for (const KPluginMetaData &metaData : plugins) {
            // Kiosk restrictions set by the administrator.
            if (seen.contains(metaData.pluginId()) || !KAuthorized::authorizeControlModule(metaData.pluginId())) {
                continue;
            }
            if (auto module = Module::fromMetaData(metaData, platform)) {
                seen.insert(module->id);
                result.append(*std::move(module));
            }
        }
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

QVariantList ModuleCatalog::sections() const
{
    QVariantList result;
    for (const Section &section : Sections::all()) {
        const bool used = std::ranges::any_of(m_modules, [&section](const Module &m) {
            return m.section == QLatin1StringView(section.id);
        });
        if (used) {
            result.append(toMap(section));
        }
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

QVariantList ModuleCatalog::modulesIn(const QString &sectionId) const
{
    QVariantList result;
    for (const Module &module : m_modules) {
        if (module.section == sectionId) {
            result.append(toMap(module));
        }
    }
    return result;
}

QVariantList ModuleCatalog::recommended() const
{
    QVariantList result;
    for (const char *id : Sections::recommendedModules()) {
        if (const Module *module = find(QString::fromLatin1(id))) {
            result.append(toMap(*module));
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
    for (const Module &module : m_modules) {
        const QString name = folded(module.name);
        const QString everything = name + u'\n' + folded(module.description) + u'\n' + folded(module.keywords);
        const auto allIn = [&words](const QString &text) {
            return std::ranges::all_of(words, [&text](const QString &word) {
                return text.contains(word);
            });
        };
        if (!allIn(everything)) {
            continue;
        }
        const int rank = name.startsWith(words.first()) && allIn(name) ? 0 : allIn(name) ? 1 : 2;
        ranked[rank].append(toMap(module));
    }
    return ranked[0] + ranked[1] + ranked[2];
}
