// Desktop of a new account. Plasma does not follow links here: each global theme has its copy.

for (const desktop of desktopsForActivity(currentActivity())) {
    desktop.wallpaperPlugin = "org.kde.image";
}
loadTemplate("org.plasmacenter.taskbar");
