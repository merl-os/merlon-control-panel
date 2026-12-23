#!/usr/bin/env bash
# Rehace las vistas previas de los temas globales con las capturas de scripts/desktop.sh.
#
#   scripts/desktop.sh <carpeta> && distro/tools/previews.sh <carpeta>
set -euo pipefail

themes="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/rootfs/usr/share/plasma/look-and-feel"
wallpapers="${themes}/../../wallpapers/PlasmaCenter/contents"
for theme in light dark; do
  out="${themes}/org.plasmacenter.${theme}/contents/previews"
  images=images && [[ "${theme}" == light ]] || images=images_dark
  mkdir -p "${out}"
  magick "$1/${theme}-desktop.png" -strip -resize 600x "${out}/preview.png"
  magick "$1/${theme}-desktop.png" -strip -quality 90 "${out}/fullscreenpreview.jpg"
  magick "${wallpapers}/${images}/3840x2160.jpg" -strip -resize 600x "${out}/splash.png"
done
