#!/usr/bin/env bash
# Cambia la bandeja de Plasma por la nuestra en las barras que ya existen, sin mover nada más: un
# panel no cambia solo al actualizar el paquete. Conserva los widgets que tenga dentro.
#
#   scripts/usetray.sh          pone la nuestra
#   scripts/usetray.sh --undo   vuelve a la de Plasma
set -euo pipefail

OLD=org.kde.plasma.systemtray NEW=org.plasmacenter.tray
[[ "${1:-}" == --undo ]] && { OLD=org.plasmacenter.tray; NEW=org.kde.plasma.systemtray; }
CONFIG="${XDG_CONFIG_HOME:-${HOME}/.config}/plasma-org.kde.plasma.desktop-appletsrc"

[[ -e "/usr/lib64/qt6/plugins/plasma/applets/${NEW}.so" ]] || { echo "Falta ${NEW}: instala el paquete plasmacenter-desktop y reinicia." >&2; exit 1; }
grep -qx "plugin=${OLD}" "${CONFIG}" || { echo "Ninguna barra tiene ${OLD}: no hay nada que cambiar."; exit 0; }

service=plasma-plasmashell.service
managed() { systemctl --user is-active --quiet "${service}" 2>/dev/null; }
if managed; then
  start() { systemctl --user start "${service}"; }
  stop() { systemctl --user stop "${service}"; }
else
  start() { setsid plasmashell --no-respawn >/dev/null 2>&1 & }
  stop() { kquitapp6 plasmashell >/dev/null 2>&1 || true; for _ in {1..50}; do pgrep -x -u "${UID}" plasmashell >/dev/null || return 0; sleep 0.1; done; return 1; }
fi

# Cerrado, porque al salir guarda sus ajustes y pisaría el cambio.
stop
trap start EXIT
copy="${CONFIG}.$(date +%F_%H%M%S).bak"
cp -a "${CONFIG}" "${copy}"
sed -i "s/^plugin=${OLD}\$/plugin=${NEW}/" "${CONFIG}"
echo "Hecho: ${NEW}. Copia de antes en ${copy}"
