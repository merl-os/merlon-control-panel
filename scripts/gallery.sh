#!/usr/bin/env bash
# Opens each page (all of them by default) in the throwaway session of sandbox.sh and saves in the
# given folder a screenshot and a log per page, plus sheets with the screenshots together.
# Fails if any page closes by itself, does not get to draw itself or its QML does not load.
#
#   scripts/gallery.sh <folder> [kcm_id|section...]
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
    echo "Pages with failures:" && cat "${OUT}/failed.txt"
    exit 1
  fi
  echo "No failures: $(find "${OUT}" -name '*.shot.png' | wc -l) pages in ${OUT}"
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
    echo "$1: exit code ${status}" >>failed.txt
  fi
  # A module whose QML does not load shows a message, but the app stays open.
  grep -hE 'Error loading QML|is not a type|unavailable$|opens without the Windows 11 look' "$1.shot.log" | sed "s/^/$1: /" >>failed.txt || true
}
export -f shoot
printf '%s\n' "${pages[@]}" | xargs -P "${JOBS:-12}" -I{} bash -c 'shoot "$1"' _ {}
