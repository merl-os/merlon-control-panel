#!/usr/bin/env bash
# Opens the desktop of the distribution in the throwaway session of sandbox.sh and captures it: desktop,
# windows, Start menu, notifications, quick settings and tray.
#
#   scripts/dev.sh distro && scripts/desktop.sh <folder>
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  mkdir -p "$1"
  session() { # session <name> <theme> [state of the menu]
    SANDBOX_DISTRO=1 SANDBOX_THEME="$2" SANDBOX_WIDTH=1600 timeout 60 \
      "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/desktop.sh --inside "$1" "${3:-}" >"${OUT}/$1.log" 2>&1
  }
  OUT="$1"
  session light light &
  session dark dark &
  session search light 'search.text = "con";' &
  session apps dark 'showingAll = true;' &
  # More than four sessions at once can bring down the graphics driver.
  wait
  session switch dark &
  session panels-light light &
  session panels-dark dark &
  wait
  ls "${OUT}"/*.png
  # Warnings from our QML. Those of Plasma do not count.
  ! grep -hE 'org\.plasmacenter.*(Error|Warning|TypeError|not |Unable|[Ff]ailed)|org\.plasmacenter[^ ]*\.qml:[0-9]+' "${OUT}"/*.log | sort | uniq -c | grep . || exit 1
  [[ "$(ls "${OUT}"/*.png | wc -l)" == 23 ]] || { echo "FAIL: screenshots are missing" && exit 1; }
  exit 0
fi

name="$2"
STARTMENU="${3:-}"
unset LIBGL_ALWAYS_SOFTWARE
export KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1
shot() { timeout 12 spectacle -b -n -f -o "/tmp/out/${name}-$1.png" 2>/dev/null; }
script() { gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.kde.PlasmaShell.evaluateScript "$1"; }
wait_for() { for _ in {1..60}; do "$@" >/dev/null 2>&1 && return; sleep 0.25; done; }

mkdir -p "${HOME}"/{Documents,Pictures,Music,Downloads,Desktop}
printf 'XDG_%s_DIR="$HOME/%s"\n' DESKTOP Desktop DOCUMENTS Documents PICTURES Pictures MUSIC Music DOWNLOAD Downloads >"${HOME}/.config/user-dirs.dirs"
echo hello >"${HOME}/Documents/Report.txt"
# Without the Welcome Center, which covers the desktop.
kwriteconfig6 --file plasma-welcomerc --group General --key LastSeenVersion "$(plasmashell --version | grep -oE '[0-9.]+$')"
kbuildsycoca6 >/dev/null 2>&1 || true
if [[ "${name}" == switch ]]; then
  # Apply the theme with a window already open: its title bar must look like the others.
  plasma-apply-lookandfeel -a org.kde.breezedark.desktop
  dolphin "${HOME}" >/dev/null 2>&1 &
  sleep 3
  plasma-apply-lookandfeel -a org.plasmacenter.dark
  sleep 3
  shot windows
  exit 0
fi
if [[ -n "${STARTMENU:-}" ]]; then
  # A copy of the menu that opens already searching, or with the full list: there is nobody here to type.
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
  # A program without an identifier does not leave its notifications in the list.
  notify() { notify-send -h string:desktop-entry:"$1" -a "$2" -i "$3" "${@:4}"; }
  notify org.kde.dolphin Dolphin folder "Copy finished" "128 files have been copied to Documents."
  notify org.kde.discover Discover system-software-update "Updates installed" "Restart the computer to finish." -A "a=Restart" -A "b=Later" >/dev/null &
  sleep 1
  # The one below was already on screen: it has to move so that this one, more urgent, fits.
  notify org.kde.plasmashell Power battery-caution "Low battery" "Connect the charger." -u critical
  sleep 1.5
  shot notifications
  press notifications
  sleep 2
  shot center
  # Only what has a shortcut can be opened from here.
  script 'panels()[0].widgets().find(w => w.type === "org.plasmacenter.quicksettings").globalShortcut = "Meta+F9";' >/dev/null
  sleep 1
  press quicksettings
  sleep 2
  shot quicksettings
  press quicksettings
  # What is behind the arrow and, then, everything in sight.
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
