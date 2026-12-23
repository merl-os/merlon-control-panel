#!/usr/bin/env bash
# Compila y prueba dentro del devcontainer (Podman, sin red) y ejecuta en el host.
# El contenedor solo ve este repositorio: ni $HOME, ni D-Bus, ni Wayland.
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
    # sandbox.sh lo usa en el host, que puede no tenerlo.
    [[ -e build/tools/dbus-daemon ]] || install -D /usr/bin/dbus-daemon build/tools/dbus-daemon
    # Y distro.sh, las fuentes de la distribución que vienen de paquetes de Fedora.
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
    # shot <fichero.png> [página]: captura la ventana sin abrirla en el escritorio
    build && QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_QUICK_BACKEND=software QT_FORCE_STDERR_LOGGING=1 \
      exec "${BIN}" --screenshot "$@" ;;
  install|uninstall)
    # El contenedor no ve $HOME: deja los ficheros en build/stage y se copian desde aquí.
    prefix="${1:-${HOME}/.local}"
    build
    in_container bash -c 'rm -rf build/stage && cmake --install build --prefix build/stage >/dev/null'
    (cd "${ROOT}/build/stage" && find . -type f -printf '%P\n') | while read -r file; do
      if [[ "${cmd}" == install ]]; then
        install -D -m "$(stat -c %a "${ROOT}/build/stage/${file}")" "${ROOT}/build/stage/${file}" "${prefix}/${file}"
      else
        rm -f "${prefix}/${file}"
      fi
      echo "${prefix}/${file}"
    done
    ;;
  distro)
    # Aplicación y añadidos de la distribución tal como quedan en el sistema: sandbox.sh y el RPM.
    build
    in_container bash -c 'rm -rf build/distro-root && export DESTDIR=/workspace/build/distro-root &&
      cmake --install build --prefix /usr >/dev/null && cmake --install build --prefix /usr --component distro >/dev/null' ;;
  rpm)
    # Compila aparte, desde una copia de los ficheros del repositorio (también los que aún no
    # están en un commit), y pasa las pruebas. Los paquetes quedan en build/rpm/RPMS.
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
Uso: scripts/dev.sh <orden>
  image                   Construye la imagen del devcontainer (necesita red)
  build                   Compila en el contenedor
  test [args de ctest]    Compila y pasa las pruebas; una sola: test -R navigator
  run [kcm_id|sección]    Compila y abre la aplicación en el host
  run --list-modules      Muestra en qué sección cae cada módulo instalado
  shot <png> [página]     Captura la ventana sin mostrarla
  install [prefijo]       Instala la aplicación solo para este usuario (~/.local)
  uninstall [prefijo]     Quita lo que puso install
  distro                  Deja en build/distro-root lo que lleva la distribución
  rpm                     Crea los paquetes de la distribución en build/rpm
  shell | exec <cmd...>   Terminal u orden dentro del contenedor
EOF
    ;;
esac
