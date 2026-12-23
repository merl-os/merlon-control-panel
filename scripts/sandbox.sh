#!/usr/bin/env bash
# Ejecuta una orden en una sesión de Plasma desechable: KWin virtual, D-Bus privado, sin red
# ni bus del sistema, y con un $HOME en memoria que solo lleva una copia del tema del usuario.
# Nada de lo que se haga dentro llega a la configuración ni al equipo reales.
#
#   scripts/sandbox.sh <carpeta de salida> <orden...>
#
# SANDBOX_COLORS=BreezeLight cambia el esquema de colores del usuario por otro instalado.
# SANDBOX_SCALE=1.7 cambia la escala de la pantalla.
# SANDBOX_DISTRO=1 pone los valores de serie de la distribución (distro/rootfs) sobre los del
# sistema, sin nada de la configuración del usuario.
# Dentro, el repositorio está en /tmp/app (solo lectura) y la carpeta de salida en /tmp/out.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "${1:-}" != "--inside" ]]; then
  OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
  shift
  theme=()
  for file in kdeglobals kwinrc plasmarc kcminputrc kxkbrc plasma-localerc kdedefaults; do
    [[ -e "${HOME}/.config/${file}" ]] && theme+=(--ro-bind "${HOME}/.config/${file}" "/tmp/theme/${file}")
  done
  # Los iconos que el usuario tenga en su carpeta: sin ellos saldrían todos genéricos.
  [[ -d "${HOME}/.local/share/icons" ]] && theme+=(--ro-bind "${HOME}/.local/share/icons" /var/home/sandbox/.local/share/icons)
  distro=()
  if [[ -n "${SANDBOX_DISTRO:-}" ]]; then
    theme=()
    distro=(--overlay-src /etc --overlay-src "${ROOT}/distro/rootfs/etc" --ro-overlay /etc
      --overlay-src /usr/share/fonts --overlay-src "${ROOT}/distro/rootfs/usr/share/fonts"
      --overlay-src "${ROOT}/build/tools/fonts" --ro-overlay /usr/share/fonts)
  fi
  # KWin no arranca sin GPU; las de NVIDIA usan además sus propios nodos.
  gpu=()
  for device in /dev/dri /dev/nvidia*; do
    [[ -e "${device}" ]] && gpu+=(--dev-bind "${device}" "${device}")
  done
  exec bwrap --ro-bind / / "${distro[@]}" --dev /dev "${gpu[@]}" --proc /proc \
    --tmpfs /tmp --tmpfs /run/user --dir "/run/user/${UID}" --tmpfs /run/dbus \
    --tmpfs /var/home --dir /var/home/sandbox \
    "${theme[@]}" --ro-bind "${ROOT}" /tmp/app --bind "${OUT}" /tmp/out \
    --unshare-pid --unshare-net --unshare-ipc --die-with-parent --new-session \
    --clearenv --setenv PATH /usr/bin --setenv LANG "${LANG:-C.UTF-8}" \
    --setenv SANDBOX_COLORS "${SANDBOX_COLORS:-}" --setenv JOBS "${JOBS:-}" \
    --setenv SANDBOX_DISTRO "${SANDBOX_DISTRO:-}" --setenv XDG_CONFIG_DIRS "/etc/xdg:/usr/share/kde-settings/kde-profile/default/xdg" \
    --setenv SANDBOX_SCALE "${SANDBOX_SCALE:-1}" \
    --setenv HOME /var/home/sandbox --setenv XDG_RUNTIME_DIR "/run/user/${UID}" \
    --chdir /tmp/out /tmp/app/scripts/sandbox.sh --inside "$@"
fi
shift

# Las caídas de aquí dentro no deben llegar al gestor de fallos del escritorio real.
ulimit -c 0
export KDE_DEBUG=1

chmod 700 "${XDG_RUNTIME_DIR}"
mkdir -p "${HOME}/.config"
[[ -d /tmp/theme ]] && cp -r /tmp/theme/. "${HOME}/.config/"
if [[ -n "${SANDBOX_COLORS}" ]]; then
  rm -rf "${HOME}/.config/kdedefaults" "${HOME}/.config/kdeglobals"
  icons=breeze
  [[ "${SANDBOX_COLORS}" == *Dark* ]] && icons=breeze-dark
  { cat "/usr/share/color-schemes/${SANDBOX_COLORS}.colors" && printf '\n[Icons]\nTheme=%s\n' "${icons}"; } >"${HOME}/.config/kdeglobals"
fi

if [[ -n "${SANDBOX_DISTRO}" ]]; then
  # En una sesión de verdad lo hace startplasma.
  . /etc/xdg/plasma-workspace/env/text-rendering.sh
fi

export XDG_CURRENT_DESKTOP=KDE XDG_SESSION_TYPE=wayland KDE_FULL_SESSION=true KDE_SESSION_VERSION=6
export PLASMACENTER_SANDBOX=1 # las pruebas con módulos reales solo se atreven aquí
# OpenGL por programa y no QT_QUICK_BACKEND=software: ese no tiñe los iconos de Kirigami ni
# tiene los mismos tipos de texto.
export QT_FORCE_STDERR_LOGGING=1 LIBGL_ALWAYS_SOFTWARE=1
export WAYLAND_DISPLAY=wayland-sandbox QT_QPA_PLATFORM=wayland
DBUS_SESSION_BUS_ADDRESS="$(/tmp/app/build/tools/dbus-daemon --session --fork --print-address --address="unix:path=${XDG_RUNTIME_DIR}/bus")"
export DBUS_SESSION_BUS_ADDRESS

env -u WAYLAND_DISPLAY -u QT_QPA_PLATFORM -u LIBGL_ALWAYS_SOFTWARE \
  kwin_wayland --virtual --width "${SANDBOX_WIDTH:-1400}" --height 900 --no-lockscreen --socket "${WAYLAND_DISPLAY}" >/tmp/kwin.log 2>&1 &
for _ in {1..100}; do
  [[ -S "${XDG_RUNTIME_DIR}/${WAYLAND_DISPLAY}" ]] && break
  sleep 0.1
done
if [[ ! -S "${XDG_RUNTIME_DIR}/${WAYLAND_DISPLAY}" ]]; then
  cat /tmp/kwin.log >&2
  exit 1
fi
if [[ "${SANDBOX_SCALE}" != 1 ]]; then
  # La opción --scale de KWin solo vale para el modo de ventanas.
  KSCREEN_BACKEND_INPROCESS=1 kscreen-doctor "output.1.scale.${SANDBOX_SCALE}" >/tmp/kscreen.log 2>&1 || cat /tmp/kscreen.log >&2
fi
"$@"
