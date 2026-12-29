// Taskbar of 52 pixels, with its buttons in the middle of the screen.

const panel = new Panel;
panel.location = "bottom";
panel.height = 52; // with 48, icons of 32 nearly touch the line under them
panel.floating = false;
panel.floatingApplets = true; // what opens from it leaves a gap

// Two flexible spacers: Plasma then centers on the screen what is between them.
panel.addWidget("org.kde.plasma.panelspacer");
panel.addWidget("org.plasmacenter.startmenu").globalShortcut = "Alt+F1";

// Merlon Store, or what there is without it.
const store = applicationExists("appstore") ? "appstore" : "org.kde.discover";
const tasks = panel.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", ["preferred://filemanager", "preferred://browser", `applications:${store}.desktop`, "applications:plasmacenter.desktop"]);
tasks.writeConfig("iconSpacing", 1); // the side margins of the theme, once

panel.addWidget("org.kde.plasma.panelspacer");

// The icons of the applications, and what is of Plasma and our own widgets do not show.
const replaced = ["battery", "bluetooth", "brightness", "clipboard", "networkmanagement", "notifications", "volume"].map(name => "org.kde.plasma." + name);
const tray = panel.addWidget("org.plasmacenter.tray");
tray.currentConfigGroup = ["General"];
// Those that it knows and are not among the extra ones are those that the user took out.
const known = String(tray.readConfig("knownItems", "")).split(",").filter(id => id.length > 0);
const extra = String(tray.readConfig("extraItems", "")).split(",").filter(id => id.length > 0);
tray.writeConfig("knownItems", known.concat(replaced.filter(id => !known.includes(id))));
tray.writeConfig("extraItems", extra.filter(id => !replaced.includes(id)));
tray.reloadConfig();

panel.addWidget("org.plasmacenter.clipboard");
// Without the shortcut of Windows, Meta+A, that Plasma already uses for the activities.
panel.addWidget("org.plasmacenter.quicksettings");
panel.addWidget("org.plasmacenter.notifications").globalShortcut = "Meta+N";

// The last one, to be in the corner of the screen. KWin already has Meta+D for the same.
panel.addWidget("org.plasmacenter.showdesktop");
