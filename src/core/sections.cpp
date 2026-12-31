#include "sections.h"

#include <QHash>

#include <array>

namespace
{
// Same sections as Windows 11, except "Gaming", which would only hold one module.
const std::array s_sections{
    Section{"system", "merlon-computer", kli18nc("@title settings section", "System")},
    Section{"devices", "preferences-system-bluetooth", kli18nc("@title settings section", "Bluetooth & devices")},
    Section{"network", "preferences-system-network", kli18nc("@title settings section", "Network & internet")},
    Section{"personalization", "preferences-desktop-theme-global", kli18nc("@title settings section", "Personalization")},
    Section{"apps", "preferences-desktop-default-applications", kli18nc("@title settings section", "Apps")},
    Section{"accounts", "preferences-system-users", kli18nc("@title settings section", "Accounts")},
    Section{"time-language", "preferences-system-time", kli18nc("@title settings section", "Time & language")},
    Section{"accessibility", "preferences-desktop-accessibility", kli18nc("@title settings section", "Accessibility")},
    Section{"privacy", "preferences-security", kli18nc("@title settings section", "Privacy & security")},
    Section{"update",
            "system-software-update",
            kli18nc("@title settings section", "Software update"),
            nullptr,
            kli18nc("@info settings section", "Updates for the system and the firmware, installed versions"),
            true},

    Section{"taskbar",
            "taskbar",
            kli18nc("@title settings section", "Taskbar"),
            "personalization",
            kli18nc("@info settings section", "Size of the icons, space between them, which ones are in sight"),
            true,
            kli18nc("@info words to search for the Taskbar page", "panel, height, system tray, notification area, hidden icons, dock")},
    Section{"files",
            "folder",
            kli18nc("@title settings section", "File manager"),
            "apps",
            kli18nc("@info settings section", "Dolphin's behavior and views, trash")},
    Section{"about",
            "info",
            kli18nc("@title settings section", "About"),
            "system",
            kli18nc("@info settings section", "Device name and specifications, hardware and graphics information"),
            false,
            kli18nc("@info words to search for the About page", "hostname, computer name, rename PC")},
};

struct Entry {
    const char *module;
    const char *section;
};

/** A module we know: where it goes and what it looks like. */
struct Placed {
    const char *module;
    const char *section;
    const char *glyph; ///< in src/app/icons
};

// The order inside each section is the order on screen.
constexpr std::array s_modules{
    Placed{"kcm_kscreen", "system", "desktop"},
    Placed{"kcm_pulseaudio", "system", "speaker_2"},
    Placed{"kcm_notifications", "system", "alert"},
    Placed{"kcm_powerdevilprofilesconfig", "system", "power"},
    Placed{"kcm_nightlight", "system", "weather_moon"},
    Placed{"kcm_workspace", "system", "settings"},
    Placed{"kcm_kwinoptions", "system", "window"},
    Placed{"kcm_kwin_virtualdesktops", "system", "square_multiple"},
    Placed{"kcm_kwintabbox", "system", "window_apps"},
    Placed{"kcm_kwinscreenedges", "system", "full_screen_maximize"},
    Placed{"kcm_activities", "system", "board"},
    Placed{"kcm_kwinrules", "system", "window_settings"},
    Placed{"kcm_smserver", "system", "sign_out"},
    Placed{"kcm_desktoppaths", "system", "folder"},
    Placed{"kcm_krdpserver", "system", "remote"},
    Placed{"kcm_colord", "system", "color"},
    Placed{"kcm_kded", "system", "apps_settings"},
    Placed{"kcm_qtquicksettings", "system", "top_speed"},
    Placed{"kcm_debugsettings", "system", "bug"},

    Placed{"kcm_about-distro", "about", "info"},
    Placed{"kcm_energyinfo", "about", "battery_charge"},
    Placed{"kcm_cpu", "about", "developer_board"},
    Placed{"kcm_memory", "about", "ram"},
    Placed{"kcm_disks", "about", "hard_drive"},
    Placed{"kcm_block_devices", "about", "storage"},
    Placed{"kcm_sensors", "about", "temperature"},
    Placed{"kcm_pci", "about", "developer_board_lightning"},
    Placed{"kcm_usb", "about", "usb_plug"},
    Placed{"kcm_edid", "about", "tv"},
    Placed{"kcm_audio_information", "about", "desktop_speaker"},
    Placed{"kcm_network", "about", "router"},
    Placed{"kcm_samba", "about", "folder_people"},
    Placed{"kcm_firmware_security", "about", "shield_lock"},
    Placed{"kcm_interrupts", "about", "pulse"},
    Placed{"kcm_wayland", "about", "window_console"},
    Placed{"kcm_xserver", "about", "window_dev_tools"},
    Placed{"kcm_kwinsupportinfo", "about", "window_multiple"},
    Placed{"kcm_vulkan", "about", "cube"},
    Placed{"kcm_egl", "about", "cube"},
    Placed{"kcm_glx", "about", "cube"},
    Placed{"kcm_opencl", "about", "data_histogram"},
    Placed{"kcm_vaapi", "about", "video"},

    Placed{"kcm_bluetooth", "devices", "bluetooth"},
    Placed{"kcm_printer_manager", "devices", "print"},
    Placed{"kcm_mouse", "devices", "mouse"},
    Placed{"kcm_touchpad", "devices", "tap_single"},
    Placed{"kcm_keyboard", "devices", "keyboard"},
    Placed{"kcm_keys", "devices", "keyboard_shift"},
    Placed{"kcm_touchscreen", "devices", "hand_point"},
    Placed{"kcm_kwintouchscreen", "devices", "swipe_right"},
    Placed{"kcm_tablet", "devices", "pen"},
    Placed{"kcm_gamecontroller", "devices", "games"},
    Placed{"kcm_device_automounter", "devices", "usb_stick"},
    Placed{"kcm_solid_actions", "devices", "flash_play"},
    Placed{"kcm_bolt", "devices", "flash"},
    Placed{"kcm_kamera", "devices", "camera"},
    Placed{"kcm_audiocd", "devices", "disc"},

    Placed{"kcm_networkmanagement", "network", "wifi_1"},
    Placed{"kcm_proxy", "network", "globe_shield"},

    Placed{"kcm_wallpaper", "personalization", "image"},
    Placed{"kcm_colors", "personalization", "color"},
    Placed{"kcm_lookandfeel", "personalization", "paint_brush"},
    Placed{"kcm_screenlocker", "personalization", "lock_closed"},
    Placed{"kcm_fonts", "personalization", "text_font"},
    Placed{"kcm_fontinst", "personalization", "text_font_info"},
    Placed{"kcm_icons", "personalization", "icons"},
    Placed{"kcm_cursortheme", "personalization", "cursor"},
    Placed{"kcm_style", "personalization", "design_ideas"},
    Placed{"kcm_desktoptheme", "personalization", "paint_bucket"},
    Placed{"kcm_kwindecoration", "personalization", "window_header_horizontal"},
    Placed{"kcm_animations", "personalization", "arrow_bounce"},
    Placed{"kcm_kwin_effects", "personalization", "sparkle"},
    Placed{"kcm_kwin_scripts", "personalization", "code"},
    Placed{"kcm_soundtheme", "personalization", "music_note_2"},
    Placed{"kcm_splashscreen", "personalization", "window_play"},

    Placed{"kcm_componentchooser", "apps", "apps_list_detail"},
    Placed{"kcm_filetypes", "apps", "document"},
    Placed{"kcm_autostart", "apps", "rocket"},
    Placed{"kcm_kwinxwayland", "apps", "window_shield"},
    Placed{"kcm_webshortcuts", "apps", "globe_search"},
    Placed{"kcm_cddb", "apps", "disc"},

    Placed{"kcm_dolphingeneral", "files", "options"},
    Placed{"kcm_dolphinviewmodes", "files", "grid"},
    Placed{"kcm_trash", "files", "delete"},

    Placed{"kcm_users", "accounts", "people"},
    Placed{"kcm_kaccounts", "accounts", "cloud"},
    Placed{"kcm_plasmalogin", "accounts", "person_key"},

    Placed{"kcm_clock", "time-language", "clock"},
    Placed{"kcm_regionandlang", "time-language", "local_language"},
    Placed{"kcm_spellchecking", "time-language", "text_proofing_tools"},
    Placed{"kcm_nighttime", "time-language", "weather_sunny"},

    Placed{"kcm_access", "accessibility", "accessibility"},
    Placed{"kcm_virtualkeyboard", "accessibility", "keyboard_dock"},
    Placed{"kcm_plasmakeyboard", "accessibility", "keyboard"},

    Placed{"kcm_app-permissions", "privacy", "shield_checkmark"},
    Placed{"kcm_kwallet", "privacy", "key_multiple"},
    Placed{"kcm_recentFiles", "privacy", "history"},
    Placed{"kcm_baloofile", "privacy", "document_search"},
    Placed{"kcm_plasmasearch", "privacy", "search"},
    Placed{"kcm_krunnersettings", "privacy", "search_settings"},
    Placed{"kcm_push_notifications", "privacy", "alert_on"},
    Placed{"kcm_feedback", "privacy", "person_feedback"},

    Placed{"kcm_updates", "update", "options"},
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

/** What Windows 11 calls the pages that it also has, where Plasma puts it in another way. */
const std::array s_names{
    Sections::Naming{"kcm_kscreen", kli18nc("@title settings page", "Display"), kli18nc("@info", "Monitors, resolution, scale, refresh rate")},
    Sections::Naming{"kcm_pulseaudio", kli18nc("@title settings page", "Sound"), kli18nc("@info", "Volume levels, output, input, sound devices")},
    Sections::Naming{"kcm_notifications", kli18nc("@title settings page", "Notifications"), kli18nc("@info", "Alerts from apps and system, do not disturb")},
    Sections::Naming{"kcm_powerdevilprofilesconfig", kli18nc("@title settings page", "Power"), kli18nc("@info", "Sleep, screen off, power mode")},
    Sections::Naming{"kcm_nightlight", kli18nc("@title settings page", "Night light"), kli18nc("@info", "Warmer colors at night to help you sleep")},
    Sections::Naming{"kcm_bluetooth", kli18nc("@title settings page", "Bluetooth"), kli18nc("@info", "Pair and manage devices")},
    Sections::Naming{"kcm_mouse", kli18nc("@title settings page", "Mouse"), kli18nc("@info", "Buttons, pointer speed, scrolling")},
    Sections::Naming{"kcm_keyboard", kli18nc("@title settings page", "Keyboard"), kli18nc("@info", "Layouts, key repeat, advanced options")},
    Sections::Naming{"kcm_networkmanagement", kli18nc("@title settings page", "Wi-Fi & networks"), kli18nc("@info", "Known networks, Ethernet, VPN")},
    Sections::Naming{"kcm_proxy", kli18nc("@title settings page", "Proxy"), kli18nc("@info", "Proxy server for Wi-Fi and Ethernet connections")},
    Sections::Naming{"kcm_wallpaper", kli18nc("@title settings page", "Background"), kli18nc("@info", "Background image, color, slideshow")},
    Sections::Naming{"kcm_colors", kli18nc("@title settings page", "Colors"), kli18nc("@info", "Accent color, color scheme")},
    Sections::Naming{"kcm_lookandfeel", kli18nc("@title settings page", "Themes"), kli18nc("@info", "Light and dark appearance, install, manage")},
    Sections::Naming{"kcm_screenlocker", kli18nc("@title settings page", "Lock screen"), kli18nc("@info", "Lock screen images, when to lock")},
    Sections::Naming{"kcm_fonts", kli18nc("@title settings page", "Fonts"), kli18nc("@info", "Fonts of the interface, text smoothing")},
    Sections::Naming{"kcm_fontinst", kli18nc("@title settings page", "Installed fonts"), kli18nc("@info", "Install, preview, remove")},
    Sections::Naming{"kcm_cursortheme", kli18nc("@title settings page", "Mouse pointer"), kli18nc("@info", "Pointer style and size")},
    Sections::Naming{"kcm_componentchooser",
                     kli18nc("@title settings page", "Default apps"),
                     kli18nc("@info", "Defaults for web, mail, music, video and other files")},
    Sections::Naming{"kcm_autostart", kli18nc("@title settings page", "Startup apps"), kli18nc("@info", "Apps that start automatically when you sign in")},
    Sections::Naming{"kcm_users", kli18nc("@title settings page", "Users"), kli18nc("@info", "Your info, password, other people on this device")},
    Sections::Naming{"kcm_plasmalogin", kli18nc("@title settings page", "Sign-in screen"), kli18nc("@info", "Appearance, automatic sign-in")},
    Sections::Naming{"kcm_clock", kli18nc("@title settings page", "Date & time"), kli18nc("@info", "Time zones, automatic clock settings")},
    Sections::Naming{"kcm_regionandlang", kli18nc("@title settings page", "Language & region"), kli18nc("@info", "Display language, regional formats")},
    Sections::Naming{"kcm_updates", kli18nc("@title settings page", "Update options"), kli18nc("@info", "When to look for updates and install them")},
};

constexpr std::array s_recommended{
    "kcm_kscreen",
    "kcm_networkmanagement",
    "kcm_bluetooth",
    "kcm_pulseaudio",
    "kcm_wallpaper",
    "kcm_componentchooser",
    "update",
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
            return {QLatin1StringView(s_modules[i].section), int(i), true, QLatin1StringView(s_modules[i].glyph)};
        }
    }

    // Guessed modules go after the known ones, by Plasma's own weight.
    const int order = int(s_modules.size()) + weight;
    for (const Entry &fallback : s_fallbacks) {
        if (plasmaCategory == QLatin1StringView(fallback.module)) {
            return {QLatin1StringView(fallback.section), order};
        }
    }
    return {QStringLiteral("system"), order};
}

QStringList Sections::knownModules()
{
    QStringList result;
    for (const Placed &placed : s_modules) {
        result << QLatin1StringView(placed.module);
    }
    return result;
}

const Sections::Naming *Sections::naming(QStringView moduleId)
{
    const auto it = std::ranges::find_if(s_names, [moduleId](const Naming &naming) {
        return moduleId == QLatin1StringView(naming.module);
    });
    return it == s_names.end() ? nullptr : &*it;
}

std::span<const char *const> Sections::recommended()
{
    return s_recommended;
}
