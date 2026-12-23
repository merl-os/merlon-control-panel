#pragma once

#include <KLazyLocalizedString>
#include <QStringList>

#include <span>

/**
 * An entry of the sidebar or, if it has a parent, a page inside that other section.
 * The order of all() is the order on screen.
 */
struct Section {
    const char *id;
    const char *glyph; ///< in src/app/icons; for those of the sidebar, in its "color" folder
    KLazyLocalizedString name;
    const char *parent = nullptr;
    KLazyLocalizedString description = {};
    bool ownContent = false; ///< its page shows more than its modules, so it is never skipped
    KLazyLocalizedString keywords = {}; ///< other words to search for it
};

namespace Sections
{
std::span<const Section> all();
const Section *find(QStringView id);

struct Placement {
    QString section;
    int order = 0;
    bool known = false; ///< false when it was guessed from Plasma's own category
    QString glyph = {}; ///< name of our own icon, if there is one
};

/** Decides where a module goes. Never fails: unknown modules fall back to a section. */
Placement place(const QString &moduleId, const QString &plasmaCategory, int weight);

/** Ids of all those that have a place of their own, installed or not. */
QStringList knownModules();

struct Naming {
    const char *module;
    KLazyLocalizedString name;
    KLazyLocalizedString description;
};

/** Our own name for a module, or null to use the one it has in Plasma. */
const Naming *naming(QStringView moduleId);

/** Modules and sections shown on the home page, most relevant first. */
std::span<const char *const> recommended();
}
