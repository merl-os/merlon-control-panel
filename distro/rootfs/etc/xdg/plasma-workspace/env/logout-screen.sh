# shellcheck shell=sh

# A service in this folder goes before the one that Plasma installs, and is gone after signing out. Both look
# for what is ours every time: if it is uninstalled before that, there has to be one all the same.
merlon_services="${XDG_RUNTIME_DIR:-}/dbus-1/services"
if [ -n "${XDG_RUNTIME_DIR:-}" ] && mkdir -p "${merlon_services}"; then
# The screen of Ctrl+Alt+Del is taken from a shell package. Ours only has that screen, so it is only for
# the program that shows it: with the variable in the whole session, the panels would be lost from sight.
if [ -x /usr/libexec/ksmserver-logout-greeter ] && [ -e /usr/share/plasma/shells/org.plasmacenter.desktop/metadata.json ]; then
cat >"${merlon_services}/org.kde.LogoutPrompt.service" <<'SERVICE'
[D-BUS Service]
Name=org.kde.LogoutPrompt
Exec=/bin/sh -c "[ ! -e /usr/share/plasma/shells/org.plasmacenter.desktop/metadata.json ] || export PLASMA_DEFAULT_SHELL=org.plasmacenter.desktop; exec /usr/libexec/ksmserver-logout-greeter"
SERVICE
fi
# What ends the session, and shows the applications that do not let it.
if [ -x /usr/libexec/merlos-shutdown-service ] && [ -x /usr/bin/plasma-shutdown ]; then
cat >"${merlon_services}/org.kde.Shutdown.service" <<'SERVICE'
[D-BUS Service]
Name=org.kde.Shutdown
Exec=/bin/sh -c "[ ! -x /usr/libexec/merlos-shutdown-service ] || exec /usr/libexec/merlos-shutdown-service; exec /usr/bin/plasma-shutdown"
SERVICE
fi
# The folder may not have existed when D-Bus started.
gdbus call --session --dest org.freedesktop.DBus --object-path /org/freedesktop/DBus --method org.freedesktop.DBus.ReloadConfig >/dev/null 2>&1 || :
fi
unset merlon_services
