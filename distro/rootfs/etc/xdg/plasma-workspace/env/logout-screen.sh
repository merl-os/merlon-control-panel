# shellcheck shell=sh

# The screen of Ctrl+Alt+Del is taken from a shell package. Ours only has that screen, so it is only for
# the program that shows it: with the variable in the whole session, the panels would be lost from sight.
# A service in this folder goes before the one that Plasma installs, and is gone after signing out. It looks
# for our screen every time: if it is uninstalled before that, there has to be one all the same.
if [ -n "${XDG_RUNTIME_DIR:-}" ] && [ -x /usr/libexec/ksmserver-logout-greeter ] &&
   [ -e /usr/share/plasma/shells/org.plasmacenter.desktop/metadata.json ]; then
mkdir -p "${XDG_RUNTIME_DIR}/dbus-1/services" &&
cat >"${XDG_RUNTIME_DIR}/dbus-1/services/org.kde.LogoutPrompt.service" <<'SERVICE' &&
[D-BUS Service]
Name=org.kde.LogoutPrompt
Exec=/bin/sh -c "[ ! -e /usr/share/plasma/shells/org.plasmacenter.desktop/metadata.json ] || export PLASMA_DEFAULT_SHELL=org.plasmacenter.desktop; exec /usr/libexec/ksmserver-logout-greeter"
SERVICE
# The folder may not have existed when D-Bus started.
gdbus call --session --dest org.freedesktop.DBus --object-path /org/freedesktop/DBus --method org.freedesktop.DBus.ReloadConfig >/dev/null 2>&1 || :
fi
