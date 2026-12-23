#!/usr/bin/env bash
# Abre el escritorio de la distribución en la sesión desechable de sandbox.sh y lo captura:
# escritorio, ventanas, menú Inicio y paneles de la barra de tareas.
#
#   scripts/dev.sh distro && scripts/desktop.sh <carpeta>
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  mkdir -p "$1"
  session() { # session <nombre> <tema> [estado del menú]
    SANDBOX_DISTRO=1 SANDBOX_THEME="$2" SANDBOX_WIDTH=1600 timeout 60 \
      "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/desktop.sh --inside "$1" "${3:-}" >"${OUT}/$1.log" 2>&1
  }
  OUT="$1"
  session light light &
  session dark dark &
  session search light 'search.text = "con";' &
  session apps dark 'showingAll = true;' &
  wait
  ls "${OUT}"/*.png
  # Avisos de nuestros QML. Los de Plasma no cuentan.
  ! grep -hE 'org\.plasmacenter.*(Error|Warning|TypeError|not |Unable|[Ff]ailed)|org\.plasmacenter[^ ]*\.qml:[0-9]+' "${OUT}"/*.log | sort | uniq -c | grep . || exit 1
  [[ "$(ls "${OUT}"/*.png | wc -l)" == 12 ]] || { echo "FALLO: faltan capturas" && exit 1; }
  exit 0
fi

name="$2"
STARTMENU="${3:-}"
unset LIBGL_ALWAYS_SOFTWARE
export KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1
shot() { timeout 12 spectacle -b -n -f -o "/tmp/out/${name}-$1.png" 2>/dev/null; }
script() { gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.kde.PlasmaShell.evaluateScript "$1"; }
wait_for() { for _ in {1..60}; do "$@" >/dev/null 2>&1 && return; sleep 0.25; done; }

mkdir -p "${HOME}"/{Documentos,Imágenes,Música,Descargas,Escritorio}
printf 'XDG_%s_DIR="$HOME/%s"\n' DESKTOP Escritorio DOCUMENTS Documentos PICTURES Imágenes MUSIC Música DOWNLOAD Descargas >"${HOME}/.config/user-dirs.dirs"
echo hola >"${HOME}/Documentos/Informe.txt"
# Sin el Centro de bienvenida, que tapa el escritorio.
kwriteconfig6 --file plasma-welcomerc --group General --key LastSeenVersion "$(plasmashell --version | grep -oE '[0-9.]+$')"
kbuildsycoca6 >/dev/null 2>&1 || true
if [[ -n "${STARTMENU:-}" ]]; then
  # Copia del menú que se abre ya buscando, o con la lista completa: aquí no hay quien teclee.
  mkdir -p "${HOME}/.local/share/plasma/plasmoids"
  cp -r /usr/share/plasma/plasmoids/org.plasmacenter.startmenu "${HOME}/.local/share/plasma/plasmoids/"
  sed -i "s/^        search.forceActiveFocus();/&\n        ${STARTMENU}/" "${HOME}/.local/share/plasma/plasmoids/org.plasmacenter.startmenu/contents/ui/StartMenu.qml"
fi
/usr/libexec/kactivitymanagerd >/dev/null 2>&1 &
plasmashell --no-respawn >"/tmp/out/${name}-shell.log" 2>&1 &
wait_for script 'print(panels().length)'
sleep 3
shot desktop

gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.kde.PlasmaShell.activateLauncherMenu >/dev/null
sleep 2
shot start
[[ -z "${STARTMENU:-}" ]] || exit 0
gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.kde.PlasmaShell.activateLauncherMenu >/dev/null

dolphin "${HOME}" >/dev/null 2>&1 &
sleep 2
shot dolphin
/usr/bin/plasmacenter >/dev/null 2>&1 &
sleep 3
shot windows
