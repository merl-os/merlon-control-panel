#include "sections.h"

#include <QHash>

#include <array>

namespace
{
// Same sections as Windows 11, except "Gaming", which would only hold one module.
const std::array s_sections{
    Section{"system", "computer", kli18nc("@title settings section", "System")},
    Section{"devices", "preferences-system-bluetooth", kli18nc("@title settings section", "Bluetooth & devices")},
    Section{"network", "preferences-system-network", kli18nc("@title settings section", "Network & internet")},
    Section{"personalization", "preferences-desktop-theme-global", kli18nc("@title settings section", "Personalization")},
    Section{"apps", "preferences-desktop-default-applications", kli18nc("@title settings section", "Apps")},
    Section{"accounts", "system-users", kli18nc("@title settings section", "Accounts")},
    Section{"time-language", "preferences-system-time", kli18nc("@title settings section", "Time & language")},
    Section{"accessibility", "preferences-desktop-accessibility", kli18nc("@title settings section", "Accessibility")},
    Section{"privacy", "preferences-security", kli18nc("@title settings section", "Privacy & security")},
    Section{"update", "system-software-update", kli18nc("@title settings section", "Software update")},

    Section{"files",
            "system-file-manager",
            kli18nc("@title settings section", "File manager"),
            "apps",
            kli18nc("@info settings section", "Dolphin's behavior and views, trash")},
    Section{"about",
            "help-about",
            kli18nc("@title settings section", "About"),
            "system",
            kli18nc("@info settings section", "Device specifications, hardware and graphics information")},
};

struct Entry {
    const char *module;
    const char *section;
};

// The order inside each section is the order on screen.
constexpr std::array s_modules{
    Entry{"kcm_kscreen", "system"},
    Entry{"kcm_pulseaudio", "system"},
    Entry{"kcm_notifications", "system"},
    Entry{"kcm_powerdevilprofilesconfig", "system"},
    Entry{"kcm_nightlight", "system"},
    Entry{"kcm_workspace", "system"},
    Entry{"kcm_kwinoptions", "system"},
    Entry{"kcm_kwin_virtualdesktops", "system"},
    Entry{"kcm_kwintabbox", "system"},
    Entry{"kcm_kwinscreenedges", "system"},
    Entry{"kcm_activities", "system"},
    Entry{"kcm_kwinrules", "system"},
    Entry{"kcm_smserver", "system"},
    Entry{"kcm_desktoppaths", "system"},
    Entry{"kcm_krdpserver", "system"},
    Entry{"kcm_colord", "system"},
    Entry{"kcm_kded", "system"},
    Entry{"kcm_qtquicksettings", "system"},
    Entry{"kcm_debugsettings", "system"},

    Entry{"kcm_about-distro", "about"},
    Entry{"kcm_energyinfo", "about"},
    Entry{"kcm_cpu", "about"},
    Entry{"kcm_memory", "about"},
    Entry{"kcm_disks", "about"},
    Entry{"kcm_block_devices", "about"},
    Entry{"kcm_sensors", "about"},
    Entry{"kcm_pci", "about"},
    Entry{"kcm_usb", "about"},
    Entry{"kcm_edid", "about"},
    Entry{"kcm_audio_information", "about"},
    Entry{"kcm_network", "about"},
    Entry{"kcm_samba", "about"},
    Entry{"kcm_firmware_security", "about"},
    Entry{"kcm_interrupts", "about"},
    Entry{"kcm_wayland", "about"},
    Entry{"kcm_xserver", "about"},
    Entry{"kcm_kwinsupportinfo", "about"},
    Entry{"kcm_vulkan", "about"},
    Entry{"kcm_egl", "about"},
    Entry{"kcm_glx", "about"},
    Entry{"kcm_opencl", "about"},
    Entry{"kcm_vaapi", "about"},

    Entry{"kcm_bluetooth", "devices"},
    Entry{"kcm_printer_manager", "devices"},
    Entry{"kcm_mouse", "devices"},
    Entry{"kcm_touchpad", "devices"},
    Entry{"kcm_keyboard", "devices"},
    Entry{"kcm_keys", "devices"},
    Entry{"kcm_touchscreen", "devices"},
    Entry{"kcm_kwintouchscreen", "devices"},
    Entry{"kcm_tablet", "devices"},
    Entry{"kcm_gamecontroller", "devices"},
    Entry{"kcm_device_automounter", "devices"},
    Entry{"kcm_solid_actions", "devices"},
    Entry{"kcm_bolt", "devices"},
    Entry{"kcm_kamera", "devices"},
    Entry{"kcm_audiocd", "devices"},

    Entry{"kcm_networkmanagement", "network"},
    Entry{"kcm_proxy", "network"},

    Entry{"kcm_wallpaper", "personalization"},
    Entry{"kcm_colors", "personalization"},
    Entry{"kcm_lookandfeel", "personalization"},
    Entry{"kcm_screenlocker", "personalization"},
    Entry{"kcm_fonts", "personalization"},
    Entry{"kcm_fontinst", "personalization"},
    Entry{"kcm_icons", "personalization"},
    Entry{"kcm_cursortheme", "personalization"},
    Entry{"kcm_style", "personalization"},
    Entry{"kcm_desktoptheme", "personalization"},
    Entry{"kcm_kwindecoration", "personalization"},
    Entry{"kcm_animations", "personalization"},
    Entry{"kcm_kwin_effects", "personalization"},
    Entry{"kcm_kwin_scripts", "personalization"},
    Entry{"kcm_soundtheme", "personalization"},
    Entry{"kcm_splashscreen", "personalization"},

    Entry{"kcm_componentchooser", "apps"},
    Entry{"kcm_filetypes", "apps"},
    Entry{"kcm_autostart", "apps"},
    Entry{"kcm_kwinxwayland", "apps"},
    Entry{"kcm_webshortcuts", "apps"},
    Entry{"kcm_cddb", "apps"},

    Entry{"kcm_dolphingeneral", "files"},
    Entry{"kcm_dolphinviewmodes", "files"},
    Entry{"kcm_trash", "files"},

    Entry{"kcm_users", "accounts"},
    Entry{"kcm_kaccounts", "accounts"},
    Entry{"kcm_plasmalogin", "accounts"},

    Entry{"kcm_clock", "time-language"},
    Entry{"kcm_regionandlang", "time-language"},
    Entry{"kcm_spellchecking", "time-language"},
    Entry{"kcm_nighttime", "time-language"},

    Entry{"kcm_access", "accessibility"},
    Entry{"kcm_virtualkeyboard", "accessibility"},
    Entry{"kcm_plasmakeyboard", "accessibility"},

    Entry{"kcm_app-permissions", "privacy"},
    Entry{"kcm_kwallet", "privacy"},
    Entry{"kcm_recentFiles", "privacy"},
    Entry{"kcm_baloofile", "privacy"},
    Entry{"kcm_plasmasearch", "privacy"},
    Entry{"kcm_krunnersettings", "privacy"},
    Entry{"kcm_push_notifications", "privacy"},
    Entry{"kcm_feedback", "privacy"},

    Entry{"kcm_updates", "update"},
};

// Plasma category (X-KDE-System-Settings-Parent-Category) -> section, for modules
// that are not in s_modules, such as third-party ones.
constexpr std::array s_fallbacks{
    Entry{"appearance", "personalization"},
    Entry{"themes", "personalization"},
    Entry{"font", "personalization"},
    Entry{"personalization", "personalization"},
    Entry{"applications", "apps"},
    Entry{"applications-defaults", "apps"},
    Entry{"applications-permissions", "privacy"},
    Entry{"security-privacy", "privacy"},
    Entry{"search", "privacy"},
    Entry{"network", "network"},
    Entry{"networksettings", "network"},
    Entry{"hardware", "devices"},
    Entry{"input-devices", "devices"},
    Entry{"pointing-devices", "devices"},
    Entry{"keyboard", "devices"},
    Entry{"hardware-input-touchscreen", "devices"},
    Entry{"removable-storage", "devices"},
    Entry{"regionalsettings", "time-language"},
    // Not a Plasma category: ours for the modules of the Info Center.
    Entry{"kinfocenter", "about"},
};

constexpr std::array s_recommended{
    "kcm_kscreen",
    "kcm_networkmanagement",
    "kcm_bluetooth",
    "kcm_pulseaudio",
    "kcm_wallpaper",
    "kcm_componentchooser",
    "kcm_updates",
};
}

std::span<const Section> Sections::all()
{
    return s_sections;
}

const Section *Sections::find(QStringView id)
{
    const auto it = std::ranges::find_if(s_sections, [id](const Section &s) {
        return id == QLatin1StringView(s.id);
    });
    return it == s_sections.end() ? nullptr : &*it;
}

Sections::Placement Sections::place(const QString &moduleId, const QString &plasmaCategory, int weight)
{
    for (std::size_t i = 0; i < s_modules.size(); ++i) {
        if (moduleId == QLatin1StringView(s_modules[i].module)) {
            return {QLatin1StringView(s_modules[i].section), int(i), true};
        }
    }

    // Guessed modules go after the known ones, by Plasma's own weight.
    const int order = int(s_modules.size()) + weight;
    for (const Entry &fallback : s_fallbacks) {
        if (plasmaCategory == QLatin1StringView(fallback.module)) {
            return {QLatin1StringView(fallback.section), order, false};
        }
    }
    return {QStringLiteral("system"), order, false};
}

std::span<const char *const> Sections::recommendedModules()
{
    return s_recommended;
}
