#!/usr/bin/env bash
# Builds and tests inside the devcontainer (Podman, no network) and runs on the host.
# The container only sees this repository: no $HOME, no D-Bus, no Wayland.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="localhost/plasmacenter-devcontainer:f45"
BIN="${ROOT}/build/bin/plasmacenter"

in_container() {
  local tty=()
  [[ -t 0 && -t 1 ]] && tty=(-it)
  podman image exists "${IMAGE}" || build_image
  podman run --rm "${tty[@]}" \
    --network=none --userns=keep-id --cap-drop=ALL \
    --security-opt=no-new-privileges:true \
    --tmpfs /tmp:rw,nosuid,nodev,size=1g -e HOME=/tmp/dev-home \
    -v "${ROOT}:/workspace:z" -w /workspace \
    "${IMAGE}" bash -c 'mkdir -p "$HOME" && exec "$@"' -- "$@"
}

build_image() {
  podman build -t "${IMAGE}" -f "${ROOT}/.devcontainer/Containerfile" "${ROOT}/.devcontainer"
}

build() {
  in_container bash -c '
    [[ -f build/build.ninja ]] || cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    ninja -C build
    # sandbox.sh uses it on the host, which may not have it.
    [[ -e build/tools/dbus-daemon ]] || install -D /usr/bin/dbus-daemon build/tools/dbus-daemon
    # And distro.sh, the fonts of the distribution that come from Fedora packages.
    [[ -e build/tools/fonts ]] || { mkdir -p build/tools && cp -r /usr/share/fonts/cascadia-mono-fonts build/tools/fonts; }'
}

cmd="${1:-help}"
shift || true

case "${cmd}" in
  image) build_image ;;
  build) build ;;
  test)  build && in_container ctest --test-dir build --output-on-failure -j "$(nproc)" "$@" ;;
  run)   build && exec "${BIN}" "$@" ;;
  shot)
    # shot <file.png> [page]: captures the window without opening it on the desktop
    build && QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_QUICK_BACKEND=software QT_FORCE_STDERR_LOGGING=1 \
      exec "${BIN}" --screenshot "$@" ;;
  install|uninstall)
    # The container cannot see $HOME: it leaves the files in build/stage and they are copied from here.
    prefix="${1:-${HOME}/.local}"
    build
    in_container bash -c 'rm -rf build/stage && cmake --install build --prefix build/stage >/dev/null'
    (cd "${ROOT}/build/stage" && find . ! -type d -printf '%P\n') | while read -r file; do
      if [[ "${cmd}" == install && -L "${ROOT}/build/stage/${file}" ]]; then
        mkdir -p "$(dirname "${prefix}/${file}")"
        cp -Pf "${ROOT}/build/stage/${file}" "${prefix}/${file}"
      elif [[ "${cmd}" == install ]]; then
        install -D -m "$(stat -c %a "${ROOT}/build/stage/${file}")" "${ROOT}/build/stage/${file}" "${prefix}/${file}"
      else
        rm -f "${prefix}/${file}"
      fi
      echo "${prefix}/${file}"
    done
    # systemd starts the program with its full path, and that path was not known at build time.
    [[ "${cmd}" == uninstall ]] || sed -i "s,^ExecStart=[^ ]*,ExecStart=${prefix}/bin/plasmacenter," "${prefix}/share/systemd/user/plasmacenter-updates.service"
    # So that systemd learns about the timer that looks for updates; this does not start it.
    [[ "${prefix}" != "${HOME}/.local" ]] || systemctl --user daemon-reload
    ;;
  distro)
    # The app and the additions of the distribution as they end up in the system: sandbox.sh and the RPM.
    build
    in_container bash -c 'rm -rf build/distro-root && export DESTDIR=/workspace/build/distro-root &&
      cmake --install build --prefix /usr >/dev/null && cmake --install build --prefix /usr --component distro >/dev/null' ;;
  rpm)
    # Builds separately, from a copy of the files of the repository (also those that are not in a
    # commit yet), and runs the tests. The packages end up in build/rpm/RPMS.
    version="$(sed -n 's/^project(plasmacenter VERSION \([0-9.]*\).*/\1/p' "${ROOT}/CMakeLists.txt")"
    top="${ROOT}/build/rpm"
    rm -rf "${top}" && mkdir -p "${top}/SOURCES"
    (cd "${ROOT}" && git ls-files -z -co --exclude-standard | tar --null -T - --owner=0 --group=0 \
      --transform "s,^,plasmacenter-${version}/,S" -czf "${top}/SOURCES/plasmacenter-${version}.tar.gz")
    in_container rpmbuild -ba --define '_topdir /workspace/build/rpm' distro/plasmacenter.spec
    find "${top}/RPMS" "${top}/SRPMS" -name '*.rpm' ;;
  shell) in_container /bin/bash ;;
  exec)  in_container "$@" ;;
  *)
    cat <<EOF
Usage: scripts/dev.sh <command>
  image                   Build the devcontainer image (needs the network)
  build                   Build in the container
  test [ctest args]       Build and run the tests; a single one: test -R navigator
  run [kcm_id|section]    Build and open the app on the host
  run --list-modules      Show which section each installed module falls into
  shot <png> [page]       Capture the window without showing it
  install [prefix]        Install the app for this user only (~/.local)
  uninstall [prefix]      Remove what install put there
  distro                  Leave in build/distro-root what the distribution has
  rpm                     Build the packages of the distribution in build/rpm
  shell | exec <cmd...>   A terminal or a command inside the container
EOF
    ;;
esac
