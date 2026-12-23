#!/usr/bin/env bash
# Abre cada página (por defecto, todas) en la sesión desechable de sandbox.sh y guarda en la
# carpeta indicada una captura y un registro por página, más hojas con las capturas juntas.
# Falla si alguna página se cierra sola, no llega a dibujarse o su QML no carga.
#
#   scripts/gallery.sh <carpeta> [kcm_id|sección...]
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  OUT="$1"
  shift
  mkdir -p "${OUT}"
  find "${OUT}" -maxdepth 1 \( -name '*.shot.png' -o -name '*.shot.log' -o -name 'sheet-*.png' -o -name failed.txt \) -delete
  "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/gallery.sh --inside "$@"
  if command -v montage >/dev/null; then
    (cd "${OUT}" && montage -label '%t' ./*.shot.png -tile 3x3 -geometry 620x+6+6 -background '#444' -fill white sheet-%02d.png)
  fi
  if [[ -s "${OUT}/failed.txt" ]]; then
    echo "Páginas con fallos:" && cat "${OUT}/failed.txt"
    exit 1
  fi
  echo "Sin fallos: $(find "${OUT}" -name '*.shot.png' | wc -l) páginas en ${OUT}"
  exit 0
fi
shift

export APP=/tmp/app/build/bin/plasmacenter
if (($#)); then
  pages=("$@")
else
  mapfile -t pages < <("${APP}" --list-modules 2>/dev/null | awk -F'[ |]+' '/^  /{print $2}')
fi

shoot() {
  local status=0
  timeout 40 "${APP}" --screenshot "$1.shot.png" "$1" >"$1.shot.log" 2>&1 || status=$?
  if [[ ${status} -ne 0 || ! -s "$1.shot.png" ]]; then
    echo "$1: código de salida ${status}" >>failed.txt
  fi
  # Un módulo cuyo QML no carga muestra un aviso, pero la aplicación sigue abierta.
  grep -hE 'Error loading QML|is not a type|unavailable$|opens without the Windows 11 look' "$1.shot.log" | sed "s/^/$1: /" >>failed.txt || true
}
export -f shoot
printf '%s\n' "${pages[@]}" | xargs -P "${JOBS:-12}" -I{} bash -c 'shoot "$1"' _ {}
