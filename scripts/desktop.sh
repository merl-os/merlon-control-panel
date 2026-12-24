#!/usr/bin/env bash
# Abre el escritorio de la distribución en la sesión desechable de sandbox.sh y lo captura:
# escritorio, ventanas, menú Inicio, notificaciones, ajustes rápidos y bandeja.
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
  # Más de cuatro sesiones a la vez pueden tumbar el controlador gráfico.
  wait
  session switch dark &
  session panels-light light &
  session panels-dark dark &
  wait
  ls "${OUT}"/*.png
  # Avisos de nuestros QML. Los de Plasma no cuentan.
  ! grep -hE 'org\.plasmacenter.*(Error|Warning|TypeError|not |Unable|[Ff]ailed)|org\.plasmacenter[^ ]*\.qml:[0-9]+' "${OUT}"/*.log | sort | uniq -c | grep . || exit 1
  [[ "$(ls "${OUT}"/*.png | wc -l)" == 23 ]] || { echo "FALLO: faltan capturas" && exit 1; }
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
if [[ "${name}" == switch ]]; then
  # Poner el tema con una ventana ya abierta: su barra de título debe salir como en las demás.
  plasma-apply-lookandfeel -a org.kde.breezedark.desktop
  dolphin "${HOME}" >/dev/null 2>&1 &
  sleep 3
  plasma-apply-lookandfeel -a org.plasmacenter.dark
  sleep 3
  shot windows
  exit 0
fi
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
if [[ "${name}" == panels-* ]]; then
  widget() { script "print(panels()[0].widgets().find(w => w.type === 'org.plasmacenter.$1').id)" | grep -oE '[0-9]+'; }
  press() { gdbus call --session --dest org.kde.kglobalaccel --object-path /component/plasmashell --method org.kde.kglobalaccel.Component.invokeShortcut "activate widget $(widget "$1")" >/dev/null; }
  # Sin identificar, un programa no deja sus avisos en la lista.
  notify() { notify-send -h string:desktop-entry:"$1" -a "$2" -i "$3" "${@:4}"; }
  notify org.kde.dolphin Dolphin folder "Copia terminada" "Se han copiado 128 archivos en Documentos."
  notify org.kde.discover Discover system-software-update "Actualizaciones instaladas" "Reinicie el equipo para terminar." -A "a=Reiniciar" -A "b=Más tarde" >/dev/null &
  sleep 1
  # El de abajo ya estaba en pantalla: tiene que apartarse para que quepa este, más urgente.
  notify org.kde.plasmashell Energía battery-caution "Batería baja" "Conecte el cargador." -u critical
  sleep 1.5
  shot notifications
  press notifications
  sleep 2
  shot center
  # Solo se puede abrir desde aquí lo que tiene un atajo.
  script 'panels()[0].widgets().find(w => w.type === "org.plasmacenter.quicksettings").globalShortcut = "Meta+F9";' >/dev/null
  sleep 1
  press quicksettings
  sleep 2
  shot quicksettings
  press quicksettings
  # Lo que hay detrás de la flecha y, luego, todo a la vista.
  python3 -I /tmp/app/distro/tools/trayitems.py &
  tray='const t = panels()[0].widgets().find(w => w.type === "org.plasmacenter.tray"); t.currentConfigGroup = ["General"];'
  script "${tray} t.globalShortcut = 'Meta+F8';" >/dev/null
  sleep 2.5
  press tray
  sleep 1.5
  shot tray
  script "${tray} t.writeConfig('showAllItems', true); t.reloadConfig();" >/dev/null
  press tray
  sleep 1.5
  shot tray-all
  exit 0
fi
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
