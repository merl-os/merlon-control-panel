// Taskbar of 48 pixels, with its buttons in the middle of the screen.

const panel = new Panel;
panel.location = "bottom";
panel.height = 48;
panel.floating = false;
panel.floatingApplets = true; // what opens from it leaves a gap

// Two flexible spacers: Plasma then centers on the screen what is between them.
panel.addWidget("org.kde.plasma.panelspacer");
panel.addWidget("org.plasmacenter.startmenu").globalShortcut = "Alt+F1";

const tasks = panel.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", ["preferred://filemanager", "preferred://browser", "applications:org.kde.discover.desktop", "applications:plasmacenter.desktop"]);
tasks.writeConfig("iconSpacing", 0);

panel.addWidget("org.kde.plasma.panelspacer");
panel.addWidget("org.kde.plasma.systemtray");

// Time over date, small.
const clock = panel.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("dateDisplayFormat", 2);
clock.writeConfig("dateFormat", "shortDate");
clock.writeConfig("autoFontAndSize", false);
clock.writeConfig("fontSize", 9);
clock.writeConfig("fontWeight", 400);
