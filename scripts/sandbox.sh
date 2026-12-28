#!/usr/bin/env bash
# Runs a command in a throwaway Plasma session: virtual KWin, private D-Bus, no network or system
# bus, and an in-memory $HOME that only holds a copy of the user's theme.
# Nothing done inside reaches the real settings or the real computer.
#
#   scripts/sandbox.sh <output folder> <command...>
#
# SANDBOX_COLORS=BreezeLight replaces the user's colour scheme with another installed one.
# SANDBOX_SCALE=1.7 changes the screen scale; SANDBOX_WIDTH and SANDBOX_HEIGHT, its size.
# SANDBOX_DISTRO=1 puts the distribution (what scripts/dev.sh distro leaves) on top of the system,
# without any of the user's settings. SANDBOX_THEME=dark, with its dark theme.
# SANDBOX_ROOT=<folder>, with another copy of the distribution, such as the one made by rpmtest.sh.
# Inside, the repository is at /tmp/app (read only) and the output folder at /tmp/out.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "${1:-}" != "--inside" ]]; then
  OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
  shift
  theme=()
  for file in kdeglobals kwinrc plasmarc kcminputrc kxkbrc plasma-localerc kdedefaults; do
    [[ -e "${HOME}/.config/${file}" ]] && theme+=(--ro-bind "${HOME}/.config/${file}" "/tmp/theme/${file}")
  done
  # The icons in the user's folder: without them they would all be generic.
  [[ -d "${HOME}/.local/share/icons" ]] && theme+=(--ro-bind "${HOME}/.local/share/icons" /var/home/sandbox/.local/share/icons)
  distro=()
  if [[ -n "${SANDBOX_DISTRO:-}" ]]; then
    theme=()
    SANDBOX_ROOT="${SANDBOX_ROOT:-${ROOT}/build/distro-root}"
    distro=(--overlay-src /etc --overlay-src "${SANDBOX_ROOT}/etc" --ro-overlay /etc
      --overlay-src /usr --overlay-src "${SANDBOX_ROOT}/usr" --ro-overlay /usr
      --overlay-src /usr/share/fonts --overlay-src "${SANDBOX_ROOT}/usr/share/fonts"
      --overlay-src "${ROOT}/build/tools/fonts" --ro-overlay /usr/share/fonts)
  fi
  # KWin does not start without a GPU; NVIDIA ones also use nodes of their own.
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
    --setenv SANDBOX_WIDTH "${SANDBOX_WIDTH:-1400}" --setenv SANDBOX_HEIGHT "${SANDBOX_HEIGHT:-900}" --setenv SANDBOX_THEME "${SANDBOX_THEME:-light}" \
    --setenv SANDBOX_SCALE "${SANDBOX_SCALE:-1}" \
    --setenv HOME /var/home/sandbox --setenv XDG_RUNTIME_DIR "/run/user/${UID}" \
    --chdir /tmp/out /tmp/app/scripts/sandbox.sh --inside "$@"
fi
shift

# Crashes in here must not reach the crash handler of the real desktop.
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

export XDG_CURRENT_DESKTOP=KDE XDG_SESSION_TYPE=wayland KDE_FULL_SESSION=true KDE_SESSION_VERSION=6
export PLASMACENTER_SANDBOX=1 # the tests with real modules only dare to run here
# Software OpenGL and not QT_QUICK_BACKEND=software: the latter does not tint Kirigami icons and does
# not have the same text types.
export QT_FORCE_STDERR_LOGGING=1 LIBGL_ALWAYS_SOFTWARE=1
export WAYLAND_DISPLAY=wayland-sandbox QT_QPA_PLATFORM=wayland
DBUS_SESSION_BUS_ADDRESS="$(/tmp/app/build/tools/dbus-daemon --session --fork --print-address --address="unix:path=${XDG_RUNTIME_DIR}/bus")"
export DBUS_SESSION_BUS_ADDRESS

if [[ -n "${SANDBOX_DISTRO}" ]]; then
  # startplasma itself leaves the environment variables and the values of the global theme, as when
  # you really sign in; instead of KWin it finds something that only writes down the environment.
  mkdir -p /tmp/fake-bin
  printf '#!/bin/sh\nenv | grep -E "^(XDG_CONFIG_DIRS|QSG_)" >/tmp/session-env\nexit 1\n' >/tmp/fake-bin/kwin_wayland_wrapper
  chmod +x /tmp/fake-bin/kwin_wayland_wrapper
  [[ "${SANDBOX_THEME}" == light ]] || kwriteconfig6 --file kdeglobals --group KDE --key LookAndFeelPackage "org.plasmacenter.${SANDBOX_THEME}"
  env -u WAYLAND_DISPLAY -u QT_QPA_PLATFORM -u KDE_FULL_SESSION PATH="/tmp/fake-bin:${PATH}" timeout 5 startplasma-wayland >/tmp/startplasma.log 2>&1 || true
  while IFS= read -r line; do export "${line?}"; done < <(cat /tmp/session-env || cat /tmp/startplasma.log >&2)
fi

env -u WAYLAND_DISPLAY -u QT_QPA_PLATFORM -u LIBGL_ALWAYS_SOFTWARE KWIN_WAYLAND_NO_PERMISSION_CHECKS=1 \
  kwin_wayland --virtual --width "${SANDBOX_WIDTH}" --height "${SANDBOX_HEIGHT}" --no-lockscreen --socket "${WAYLAND_DISPLAY}" >/tmp/kwin.log 2>&1 &
for _ in {1..100}; do
  [[ -S "${XDG_RUNTIME_DIR}/${WAYLAND_DISPLAY}" ]] && break
  sleep 0.1
done
if [[ ! -S "${XDG_RUNTIME_DIR}/${WAYLAND_DISPLAY}" ]]; then
  cat /tmp/kwin.log >&2
  exit 1
fi
if [[ "${SANDBOX_SCALE}" != 1 ]]; then
  # The --scale option of KWin only works in windowed mode.
  KSCREEN_BACKEND_INPROCESS=1 kscreen-doctor "output.1.scale.${SANDBOX_SCALE}" >/tmp/kscreen.log 2>&1 || cat /tmp/kscreen.log >&2
fi
"$@"
