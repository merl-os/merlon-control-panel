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
    -v "${ROOT}:/workspace:Z" -w /workspace \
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
    [[ -e build/tools/dbus-daemon ]] || install -D /usr/bin/dbus-daemon build/tools/dbus-daemon'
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
  shell | exec <cmd...>   Terminal u orden dentro del contenedor
EOF
    ;;
esac
