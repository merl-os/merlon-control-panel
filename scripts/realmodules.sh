#!/usr/bin/env bash
# Pasa realmodulestest con los módulos instalados en el equipo, dentro de la sesión desechable
# de sandbox.sh: abrir un módulo no debe escribir nada y los cambios se guardan al instante.
# Cada caso va en su propio proceso, con su $HOME y su D-Bus, y deja su registro en la carpeta.
#
#   scripts/realmodules.sh <carpeta>
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  OUT="$1"
  mkdir -p "${OUT}"
  find "${OUT}" -maxdepth 1 \( -name '*.case.log' -o -name failed.txt \) -delete
  "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/realmodules.sh --inside
  if [[ -s "${OUT}/failed.txt" ]]; then
    echo "Casos con fallos:" && cat "${OUT}/failed.txt"
    exit 1
  fi
  echo "Sin fallos: $(find "${OUT}" -name '*.case.log' | wc -l) casos"
  exit 0
fi

export TEST=/tmp/app/build/bin/realmodulestest
# El servicio de actividades escribe su configuración la primera vez que arranca. Que lo haga
# ya, y no mientras se mira qué escribe cada módulo; los casos copian el resultado.
/usr/libexec/kactivitymanagerd >/dev/null 2>&1 &
for _ in {1..60}; do [[ -s "${HOME}/.config/kactivitymanagerdrc" ]] && break; sleep 0.25; done
[[ -s "${HOME}/.config/kactivitymanagerdrc" ]] || echo "El servicio de actividades no arrancó" >>failed.txt
run_case() {
  local name="${1//[^[:alnum:]_-]/_}"
  export HOME="${HOME}/${name}"
  mkdir -p "${HOME}" && cp -r "${HOME}/../.config" "${HOME}/"
  DBUS_SESSION_BUS_ADDRESS="$(/tmp/app/build/tools/dbus-daemon --session --fork --print-address)"
  export DBUS_SESSION_BUS_ADDRESS
  if ! timeout 40 "${TEST}" "$1" >"${name}.case.log" 2>&1; then
    grep -hE -A1 '^FAIL' "${name}.case.log" >>failed.txt || echo "$1: se cerró sola" >>failed.txt
  fi
}
export -f run_case
"${TEST}" -datatags 2>/dev/null | sed -E 's/^[^ ]+ ([^ ]+) ?/\1:/; s/:$//' |
  xargs -d '\n' -P "${JOBS:-14}" -I{} bash -c 'run_case "$1"' _ {}
