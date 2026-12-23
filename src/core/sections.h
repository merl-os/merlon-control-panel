#pragma once

#include <KLazyLocalizedString>
#include <QString>

#include <span>

/**
 * An entry of the sidebar or, if it has a parent, a page inside that other section.
 * The order of all() is the order on screen.
 */
struct Section {
    const char *id;
    const char *icon;
    KLazyLocalizedString name;
    const char *parent = nullptr;
    KLazyLocalizedString description = {};
};

namespace Sections
{
std::span<const Section> all();
const Section *find(QStringView id);

struct Placement {
    QString section;
    int order = 0;
    bool known = false; ///< false when it was guessed from Plasma's own category
};

/** Decides where a module goes. Never fails: unknown modules fall back to a section. */
Placement place(const QString &moduleId, const QString &plasmaCategory, int weight);

/** Modules shown on the home page, most relevant first. */
std::span<const char *const> recommendedModules();
}
