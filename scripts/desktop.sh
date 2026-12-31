#!/usr/bin/env bash
# Opens the desktop of the distribution in the throwaway session of sandbox.sh and captures it: desktop,
# windows, Start menu, notifications, quick settings, tray and the screen of Ctrl+Alt+Del. In the quick
# settings and in that screen it also presses the buttons, with fake devices, and checks what they do. And
# the one that shows the applications that do not let the session end, with some that do not.
#
#   scripts/dev.sh distro && scripts/desktop.sh <folder>
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  mkdir -p "$1"
  session() { # session <name> <theme> [state of the menu]: in the background, when there is room
    # More than four sessions at once can bring down the graphics driver, and one that is closing still counts.
    while (($(jobs -rp | wc -l) >= 3)); do wait -n || true; done
    SANDBOX_DISTRO=1 SANDBOX_THEME="$2" SANDBOX_WIDTH=1600 timeout 90 \
      "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/desktop.sh --inside "$1" "${3:-}" >"${OUT}/$1.log" 2>&1 &
  }
  OUT="$1"
  # The longest ones, first.
  session devices dark
  SANDBOX_HEIGHT=1200 session sound dark
  session logout dark
  session shutdown light
  session panels-light light
  session panels-dark dark
  session light light
  session dark dark
  session search light 'search.text = "con";'
  session apps dark 'showingAll = true;'
  session switch dark
  session clicks light
  wait
  ls "${OUT}"/*.png
  ! grep -h '^FAIL' "${OUT}"/*.log || exit 1
  # Warnings from our QML. Those of Plasma do not count.
  ! grep -hE 'org\.plasmacenter.*(Error|Warning|TypeError|not |Unable|[Ff]ailed)|org\.plasmacenter[^ ]*\.qml:[0-9]+' "${OUT}"/*.log | sort | uniq -c | grep . || exit 1
  [[ "$(ls "${OUT}"/*.png | wc -l)" == 32 ]] || { echo "FAIL: screenshots are missing" && exit 1; }
  exit 0
fi

name="$2"
STARTMENU="${3:-}"
unset LIBGL_ALWAYS_SOFTWARE
export KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1
shot() { timeout 12 spectacle -b -n -f -o "/tmp/out/${name}-$1.png" 2>/dev/null; }
script() { gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.kde.PlasmaShell.evaluateScript "$1"; }
wait_for() { for _ in {1..60}; do "$@" >/dev/null 2>&1 && return; sleep 0.25; done; }
# expect <what> <value> <command that gives it...>: waits for it, more than needed on a busy computer.
expect() {
  for _ in {1..40}; do [[ "$("${@:3}")" == *"$2"* ]] && echo "ok     $1" && return; sleep 0.2; done
  echo "FAIL   $1: $("${@:3}")"
}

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
if [[ "${name}" == devices || "${name}" == sound ]]; then
  # A copy of the quick settings that presses what a file tells it to: there is no mouse here.
  mkdir -p "${HOME}/.local/share/plasma/plasmoids"
  cp -r /usr/share/plasma/plasmoids/org.plasmacenter.quicksettings "${HOME}/.local/share/plasma/plasmoids/"
  sed -i -e '0,/^import QtQuick$/s//&\nimport org.kde.plasma.plasma5support as Tester/' -e '/^    PlasmaNM.Handler {$/i\
    Tester.DataSource {\
        engine: "executable"\
        interval: 1000\
        connectedSources: ["cat /tmp/press 2>/dev/null \&\& rm /tmp/press"]\
        property string last\
        onNewData: (source, data) => {\
            if (data.stdout \&\& data.stdout !== last) {\
                last = data.stdout;\
                eval(last);\
            }\
        }\
    }' "${HOME}/.local/share/plasma/plasmoids/org.plasmacenter.quicksettings/contents/ui/QuickSettings.qml"
fi
if [[ "${name}" == clicks ]]; then
  # The same with the notifications, and a browser that only writes down what it is asked to open.
  mkdir -p "${HOME}"/.local/share/{plasma/plasmoids,applications}
  cp -r /usr/share/plasma/plasmoids/org.plasmacenter.notifications "${HOME}/.local/share/plasma/plasmoids/"
  sed -i -e '0,/^import QtQuick$/s//&\nimport org.kde.plasma.plasma5support as Tester/' -e '/^    id: root$/a\
    readonly property QtObject tester: Tester.DataSource {\
        engine: "executable"\
        interval: 300\
        connectedSources: ["cat /tmp/press 2>/dev/null \&\& rm /tmp/press"]\
        onNewData: (source, data) => eval(data.stdout)\
    }' "${HOME}/.local/share/plasma/plasmoids/org.plasmacenter.notifications/contents/ui/Toasts.qml"
  printf '#!/bin/sh\necho "$@" >/tmp/opened\n' >/tmp/browser && chmod +x /tmp/browser
  printf '[Desktop Entry]\nType=Application\nName=Browser\nExec=/tmp/browser %%U\nMimeType=x-scheme-handler/https;\n' >"${HOME}/.local/share/applications/browser.desktop"
  printf '[Default Applications]\nx-scheme-handler/https=browser.desktop\n' >"${HOME}/.config/mimeapps.list"
  kwriteconfig6 --file kdeglobals --group General --key BrowserApplication browser.desktop
  kbuildsycoca6 >/dev/null 2>&1
fi
if [[ "${name}" == devices || "${name}" == logout ]]; then
  DBUS_SYSTEM_BUS_ADDRESS="$(/tmp/app/build/tools/dbus-daemon --session --fork --print-address --address=unix:path=/tmp/system-bus)"
  export DBUS_SYSTEM_BUS_ADDRESS
  python3 -I /tmp/app/distro/tools/fakedevices.py >/tmp/fakedevices.log 2>&1 &
  wait_for grep -q ready /tmp/fakedevices.log || cat /tmp/fakedevices.log >&2
elif [[ "${name}" == sound ]]; then
  /tmp/app/distro/tools/fakesound.sh >/tmp/fakesound.log 2>&1 &
  wait_for grep -q ready /tmp/fakesound.log || cat /tmp/fakesound.log >&2
fi
if [[ "${name}" == logout ]]; then
  # What opens it has to see the fake devices too.
  dbus-update-activation-environment DBUS_SYSTEM_BUS_ADDRESS
  # A copy of our screen that, once open, does what a file tells it to.
  mkdir -p "${HOME}/.local/share/plasma/shells" "${HOME}/.local/share/applications"
  cp -r /usr/share/plasma/shells/org.plasmacenter.desktop "${HOME}/.local/share/plasma/shells/"
  sed -i '/^    id: screen$/a\
    Plasma5Support.DataSource {\
        engine: "executable"\
        connectedSources: ["sleep 1; cat /tmp/press"]\
        onNewData: (source, data) => {\
            disconnectSource(source);\
            eval(data.stdout);\
        }\
    }' "${HOME}/.local/share/plasma/shells/org.plasmacenter.desktop/contents/logout/Logout.qml"
  ask() { # ask <method> <what to do>: opens it as Plasma does
    rm -f /tmp/seen
    echo "$2" >/tmp/press
    gdbus call --session --dest org.kde.LogoutPrompt --object-path /LogoutPrompt --method "org.kde.LogoutPrompt.$1" >/dev/null
  }
  seen() { cat /tmp/seen 2>&1; }
  screens() { echo "$(pgrep -cf '^/usr/libexec/ksmserver-logout-greeter') open"; }
  look='connectSource(`echo ${find(screen, "taskManagerButton") ? "there" : "missing"} >/tmp/seen`)'
  close() { pkill -f '^/usr/libexec/ksmserver-logout-greeter' && expect "${1:-it is closed}" "0 open" screens; }

  ask promptAll "${look}"
  expect "without the Task Manager installed, its button is not there" missing seen
  close
  printf '[Desktop Entry]\nType=Application\nName=Task Manager\nExec=touch /tmp/opened\nX-KDE-Shortcuts=Ctrl+Shift+Esc\n' >"${HOME}/.local/share/applications/taskmanager.desktop"
  kbuildsycoca6 >/dev/null 2>&1
  ask promptReboot "${look}"
  expect "nor when confirming a restart" missing seen
  close
  ask promptAll "${look}"
  expect "with it installed, it is" there seen
  sleep 0.5
  shot screen
  close
  ask promptAll 'find(screen, "taskManagerButton").click()'
  expect "it opens the Task Manager" opened ls /tmp
  expect "and closes the screen" "0 open" screens
  exit 0
fi
if [[ "${name}" == shutdown ]]; then
  python3 -I /tmp/app/distro/tools/fakesession.py >/tmp/session.log 2>&1 &
  wait_for grep -q ready /tmp/session.log || cat /tmp/session.log >&2
  dbus-update-activation-environment --all 2>/dev/null
  mkdir -p "${HOME}/.local/share/applications"
  for app in "asks Notebook accessories-text-editor" "freezes Pictures gwenview" "ignores Terminal utilities-terminal"; do
    read -r how title icon <<<"${app}"
    printf '[Desktop Entry]\nType=Application\nName=%s\nIcon=%s\nExec=true\n' "${title}" "${icon}" >"${HOME}/.local/share/applications/stubborn-${how}.desktop"
  done
  kbuildsycoca6 >/dev/null 2>&1
  for app in "asks Shopping" "freezes Holidays" "ignores Backup"; do
    read -r how title <<<"${app}"
    /tmp/app/build/bin/stubbornapp "${how}" "${title}" >/dev/null 2>&1 &
  done
  dolphin "${HOME}" >/dev/null 2>&1 & # this one does close
  sleep 4
  end() { gdbus call --session --dest org.kde.Shutdown --object-path /Shutdown --method "org.kde.Shutdown.$1" >/dev/null; }
  running() { pgrep -cf '^/usr/libexec/merlos-shutdown$'; }
  done_() { cat /tmp/session.log; }
  end logout
  expect "ours is the one that ends the session" 1 running
  # KWin takes some seconds to say that one does not respond.
  sleep 10
  shot blockers
  expect "one that closes is not waited for" 0 pgrep -cx dolphin
  expect "and nothing is forced on the others" 3 pgrep -cx stubbornapp
  pkill -KILL -x stubbornapp
  expect "without them, the session ends" quit done_
  exit 0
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
if [[ "${name}" == clicks ]]; then
  # What a click on each notification opens.
  # With a number, because Plasma says nothing if it reads the same twice.
  ask() { echo >>/tmp/asked; echo "$1 // $(wc -l </tmp/asked)" >/tmp/press.new && mv /tmp/press.new /tmp/press; }
  click() { # click <title>: once it is on screen
    rm -f /tmp/clicked
    for _ in {1..20}; do
      ask "for (let i = 0; i < toasts.count; ++i) { const card = toasts.objectAt(i).card; if (card.entry.summary === '$1') {
        tester.connectSource('touch /tmp/clicked # $1'); if (card.clickable) { card.opened(); } break; } }"
      sleep 0.4
      [[ -e /tmp/clicked ]] && return
    done
    echo "FAIL   it does not appear: $1"
  }
  opened() { cat /tmp/opened 2>&1; }
  notify-send -A default=Open "With an action" >/tmp/opened &
  click "With an action"
  expect "a notification does its action" default opened
  notify-send "With a link" '<a href="https://example.org/a?b=1&amp;c=2">Open it</a>'
  click "With a link"
  expect "without one, it opens its link" "https://example.org/a?b=1&c=2" opened
  notify-send "With an address" "See https://example.org/written."
  click "With an address"
  expect "also if it is only written" "https://example.org/written" opened
  dolphin "${HOME}" >/dev/null 2>&1 &
  sleep 2
  /usr/bin/plasmacenter >/dev/null 2>&1 &
  sleep 3
  active() {
    rm -f /tmp/active
    ask 'tester.connectSource(`echo ${windows.data(windows.activeTask, TaskManager.AbstractTasksModel.AppId)} >/tmp/active # ${Date.now()}`)'
    for _ in {1..20}; do [[ -s /tmp/active ]] && break; sleep 0.1; done
    cat /tmp/active 2>&1
  }
  expect "with another window in front" plasmacenter active
  notify-send -h string:desktop-entry:org.kde.dolphin "Without anything else"
  click "Without anything else"
  expect "and, if not, the window of its application" org.kde.dolphin active
  exit 0
fi
if [[ "${name}" == devices || "${name}" == sound ]]; then
  # Plasma looks at the file once a second and, on a busy computer, it can miss one or give it twice.
  # That is why each press has a number, so that it is done only once, and confirms that it has been
  # done; if not, it is repeated.
  taps=0
  tap() {
    taps=$((taps + 1))
    for _ in 1 2 3; do
      echo "$1; root.settings.connectSource('touch /tmp/tapped${taps}')" >/tmp/press.new && mv /tmp/press.new /tmp/press
      for _ in {1..60}; do [[ -e "/tmp/tapped${taps}" ]] && return; sleep 0.05; done
    done
    echo "FAIL   cannot be pressed: $1"
  }
  value() { gdbus call "$1" --dest "$2" --object-path "$3" --method org.freedesktop.DBus.Properties.Get "$4" "$5" 2>&1; }
  night() { value --session org.kde.KWin.NightLight /org/kde/KWin/NightLight org.kde.KWin.NightLight "$1"; }
  powered() { value --system org.bluez /org/bluez/hci0 org.bluez.Adapter1 Powered; }
  mouse() { value --system org.bluez /org/bluez/hci0/dev_00_00_00_00_00_03 org.bluez.Device1 Connected; }
  profile() { gdbus call --session --dest org.kde.Solid.PowerManagement --object-path /org/kde/Solid/PowerManagement/Actions/PowerProfile --method org.kde.Solid.PowerManagement.Actions.PowerProfile.currentProfile; }
  script 'panels()[0].widgets().find(w => w.type === "org.plasmacenter.quicksettings").globalShortcut = "Meta+F9";' >/dev/null
  sleep 1
  quick="$(script "print(panels()[0].widgets().find(w => w.type === 'org.plasmacenter.quicksettings').id)" | grep -oE '[0-9]+')"
  gdbus call --session --dest org.kde.kglobalaccel --object-path /component/plasmashell --method org.kde.kglobalaccel.Component.invokeShortcut "activate widget ${quick}" >/dev/null
  sleep 2
fi
if [[ "${name}" == sound ]]; then
  tap 'root.page = soundPage'
  row='((name, item) => { const find = i => i.device && i.text === name ? i : [...i.children].reduce((found, child) => found ?? find(child), null); return find(item); })'
  tap "for (const name of ['Headphones', 'Microphone']) ${row}(name, root).click()"
  expect "the output is chosen" headphones pactl get-default-sink
  expect "and the microphone" microphone pactl get-default-source
  # Also what another program changes.
  pactl set-source-volume microphone 62%
  sleep 1
  shot page
  : >/tmp/gain
  tap 'root.settings.connectSource(`echo gain ${pageLoader.item.gain} >/tmp/gain`)'
  expect "its gain is shown" "gain 62" cat /tmp/gain
  tap 'pageLoader.item.setGain(35)'
  expect "and changed" "35%" pactl get-source-volume microphone
  tap 'pageLoader.item.toggleMicrophone()'
  expect "and it is muted" yes env LC_ALL=C pactl get-source-mute microphone
  tap 'root.page = null'
  for n in {1..12}; do pactl load-module module-null-sink sink_name="extra${n}" sink_properties="node.nick=Extra${n}" >/dev/null; done
  pactl set-default-sink extra12
  sleep 1
  tap 'root.page = soundPage'
  sleep 1
  shot many
  : >/tmp/list
  tap "const row = ${row}('Extra12', root); const list = row.parent.parent.parent;
    root.settings.connectSource(\`echo \${Math.round(root.height / Screen.height * 100)}% of the screen, \${list.contentY > 0 && row.y + row.height <= list.contentY + list.height ? 'in sight' : 'hidden'} >/tmp/list\`)"
  expect "with many outputs, it stops growing" "40% of the screen" cat /tmp/list
  expect "and the one in use is in sight" "in sight" cat /tmp/list
  exit 0
fi
if [[ "${name}" == devices ]]; then
  shot tiles-before
  tap 'energyTile.click()'
  expect "with the energy saver in use, its button turns it off" "'balanced'" profile
  tap 'energyTile.click()'
  expect "and on again" "'power-saver'" profile
  tap 'nightTile.click()'
  expect "the night light comes on without setting it up" true night running
  sleep 0.5
  shot tiles-after
  tap 'nightTile.click()'
  expect "and goes off" false night enabled
  tap 'bluetoothTile.pageRequested()'
  sleep 1
  shot bluetooth-off
  tap 'root.page = null'
  tap 'bluetoothTile.click()'
  expect "the button turns Bluetooth on" true powered
  tap 'if (root.page === devicesPage) nightTile.click()'
  expect "and shows the devices" true night enabled
  sleep 1
  shot bluetooth
  # The mouse connects; the keyboard does not answer.
  row='((name, item) => { const find = i => i.model?.DeviceFullName === name ? i : [...i.children].reduce((found, child) => found ?? find(child), null); return find(item); })'
  tap "for (const name of ['Mouse', 'Keyboard']) ${row}(name, root).toggle()"
  expect "the mouse is connected" true mouse
  tap "${row}('Keyboard', root).checked = true"
  sleep 1
  shot bluetooth-connected
  tap 'root.page = null'
  tap 'bluetoothTile.click()'
  expect "and the button turns it off" false powered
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
