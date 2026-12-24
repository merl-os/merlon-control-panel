#!/usr/bin/env bash
# Replaces the tray of Plasma with ours in the taskbars that already exist, without moving anything else:
# a panel does not change by itself when the package is updated. Keeps the widgets it has inside.
#
#   scripts/usetray.sh          puts ours
#   scripts/usetray.sh --undo   goes back to that of Plasma
set -euo pipefail

OLD=org.kde.plasma.systemtray NEW=org.plasmacenter.tray
[[ "${1:-}" == --undo ]] && { OLD=org.plasmacenter.tray; NEW=org.kde.plasma.systemtray; }
CONFIG="${XDG_CONFIG_HOME:-${HOME}/.config}/plasma-org.kde.plasma.desktop-appletsrc"

[[ -e "/usr/lib64/qt6/plugins/plasma/applets/${NEW}.so" ]] || { echo "${NEW} is missing: install the plasmacenter-desktop package and restart." >&2; exit 1; }
grep -qx "plugin=${OLD}" "${CONFIG}" || { echo "No taskbar has ${OLD}: there is nothing to change."; exit 0; }

service=plasma-plasmashell.service
managed() { systemctl --user is-active --quiet "${service}" 2>/dev/null; }
if managed; then
  start() { systemctl --user start "${service}"; }
  stop() { systemctl --user stop "${service}"; }
else
  start() { setsid plasmashell --no-respawn >/dev/null 2>&1 & }
  stop() { kquitapp6 plasmashell >/dev/null 2>&1 || true; for _ in {1..50}; do pgrep -x -u "${UID}" plasmashell >/dev/null || return 0; sleep 0.1; done; return 1; }
fi

# Closed, because it saves its settings on exit and would overwrite the change.
stop
trap start EXIT
copy="${CONFIG}.$(date +%F_%H%M%S).bak"
cp -a "${CONFIG}" "${copy}"
sed -i "s/^plugin=${OLD}\$/plugin=${NEW}/" "${CONFIG}"
echo "Done: ${NEW}. The previous configuration is in ${copy}"
