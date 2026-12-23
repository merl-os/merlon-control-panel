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

// The tray only has what other applications put there: our own widgets do the rest.
const replaced = ["battery", "bluetooth", "brightness", "networkmanagement", "notifications", "volume"].map(name => "org.kde.plasma." + name);
const tray = panel.addWidget("org.kde.plasma.systemtray");
tray.currentConfigGroup = ["General"];
// Those that it knows and are not among the extra ones are those that the user took out.
const known = String(tray.readConfig("knownItems", "")).split(",").filter(id => id.length > 0);
const extra = String(tray.readConfig("extraItems", "")).split(",").filter(id => id.length > 0);
tray.writeConfig("knownItems", known.concat(replaced.filter(id => !known.includes(id))));
tray.writeConfig("extraItems", extra.filter(id => !replaced.includes(id)));
tray.reloadConfig();

// Without the shortcut of Windows, Meta+A, that Plasma already uses for the activities.
panel.addWidget("org.plasmacenter.quicksettings");
panel.addWidget("org.plasmacenter.notifications").globalShortcut = "Meta+N";
