#!/usr/bin/env bash
# Checks the default values of the distribution (what scripts/dev.sh distro leaves) in the throwaway
# session of sandbox.sh: pieces of the theme, licences of fonts and icons, which font comes out for
# each name, and whether text is smoothed with subpixels, at the normal scale and at a fractional
# one. Leaves the screenshots in the given folder.
#
#   scripts/distro.sh <folder>
set -euo pipefail

failed=0
check() { # check <what> <expected> <actual>
  if [[ "$2" == "$3" ]]; then echo "ok     $1: $3"; else echo "FAIL   $1: got \"$3\", expected \"$2\"" && failed=1; fi
}

if [[ "${1:-}" != "--inside" ]]; then
  ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
  mkdir -p "$1"

  # The OFL requires each font to be distributed with its notice and its text, and a modified version not to
  # have the same name: those included have to be, byte by byte, the published ones.
  for folder in "${ROOT}"/distro/rootfs/usr/share/fonts/*/; do
    name="$(basename "${folder}")"
    check "licence of ${name}" 1 "$(grep -c 'SIL OPEN FONT LICENSE Version 1.1' "${folder}/LICENSE.txt")"
    check "${name} not modified" "" "$(cd "${folder}" && sha256sum --quiet -c "${ROOT}/distro/${name}.sha256" 2>&1)"
    check "${name}, extra or missing files" "" "$(diff <(awk '{print $2}' "${ROOT}/distro/${name}.sha256" | sort) <(cd "${folder}" && printf '%s\n' * | sort))"
  done

  # Global themes can only name things that exist.
  share="${ROOT}/build/distro-root/usr/share"
  for theme in light dark; do
    defaults="${share}/plasma/look-and-feel/org.plasmacenter.${theme}/contents/defaults"
    value() { sed -n "s/^$1=//p" "${defaults}" | tail -n "${2:-1}" | head -1; }
    exists() { [[ -e "${share}/$1" || -e "/usr/share/$1" ]] && echo yes || echo "no: $1"; }
    check "theme ${theme}: colours" yes "$(exists "color-schemes/$(value ColorScheme).colors")"
    check "theme ${theme}: icons" yes "$(exists "icons/$(sed -n '/Icons/,/^$/s/^Theme=//p' "${defaults}")/index.theme")"
    check "theme ${theme}: pointer" yes "$(exists "icons/$(value cursorTheme)/cursors")"
    check "theme ${theme}: wallpaper" yes "$(exists "wallpapers/$(value Image)/contents/images")"
    check "theme ${theme}: Plasma style" yes "$(exists "plasma/desktoptheme/$(value name)/metadata.json")"
  done
  check "icons without broken links" "" "$(find "${share}/icons" -xtype l | head -3)"
  check "licence of the icons" 3 "$(cat "${share}"/icons/PlasmaCenter*/LICENSE "${ROOT}/src/app/icons/LICENSE" | grep -c 'Permission is hereby granted, free of charge')"

  for scale in 1 1.7; do
    SANDBOX_DISTRO=1 SANDBOX_SCALE="${scale}" SANDBOX_WIDTH=2400 \
      "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "$1" /tmp/app/scripts/distro.sh --inside "${scale}" >"$1/${scale}.log" 2>&1 &
    jobs+=($!)
  done
  for job in "${jobs[@]}"; do wait "${job}" || failed=1; done
  grep -hE '^(ok|FAIL) ' "$1/1.log" "$1/1.7.log" || true
  # The name of the account is grey on grey: it only has coloured pixels if there are subpixels.
  coloured() { # coloured <screenshot> <scale>
    magick "$1" -alpha off -crop "$(awk -v s="$2" 'BEGIN { printf "%dx%d+%d+%d", 130*s, 36*s, 82*s, 68*s }')" +repage \
      -separate \( -clone 0-2 -evaluate-sequence max \) \( -clone 0-2 -evaluate-sequence min \) \
      -delete 0-2 -compose difference -composite -threshold 5% -format '%[fx:round(mean*w*h)]' info:
  }
  for scale in 1 1.7; do
    count="$(coloured "$1/distro-${scale}.png" "${scale}")"
    check "text with subpixels at scale ${scale}" yes "$( ((count > 100)) && echo yes || echo "no (${count} pixels)")"
  done
  # If this fails, what is measured above is not the text.
  check "coloured pixels without subpixels" 0 "$(coloured "$1/distro-1.7-gray.png" 1.7)"
  exit "${failed}"
fi

scale="$2"
if [[ "${scale}" == 1 ]]; then
  # Each property is a list, and only its first value counts.
  family() { fc-match -f '%{family[0]}' "$1"; }
  check "sans-serif" Selawik "$(family sans-serif)"
  check "system-ui" Selawik "$(family system-ui)"
  check "monospace" "Cascadia Mono" "$(family monospace)"
  check "Segoe UI" Selawik "$(family 'Segoe UI')"
  check "Segoe UI Variable" Selawik "$(family 'Segoe UI Variable')"
  check "Segoe UI Semibold" Semibold "$(fc-match -f '%{style[0]}' 'Segoe UI Semibold')"
  check "Consolas" "Cascadia Mono" "$(family Consolas)"
  check "Cyrillic" "Noto Sans" "$(family 'Selawik:charset=0436')"
  check "emoji" "Noto Color Emoji" "$(family emoji)"
  check "serif" "Noto Serif" "$(family serif)"
  check "bold" Bold "$(fc-match -f '%{style[0]}' 'Selawik:bold')"
  check "smoothing" "rgba=1 hintstyle=1 lcdfilter=1" "$(fc-match -f 'rgba=%{rgba[0]} hintstyle=%{hintstyle[0]} lcdfilter=%{lcdfilter[0]}' sans-serif)"
  check "Plasma font" "Selawik,10.5" "$(kreadconfig6 --file kdeglobals --group General --key font | cut -d, -f1,2)"

  gdbus wait --session --timeout 30 org.kde.KWin
  check "KWin uses our decoration" org.plasmacenter.decoration \
    "$(gdbus call --session --dest org.kde.KWin --object-path /KWin --method org.kde.KWin.supportInformation | grep -oE 'Plugin: org\.[a-z.]+' | head -1 | cut -d' ' -f2)"
  check "colours of the theme applied" "243,243,243" "$(kreadconfig6 --file kdeglobals --group Colors:Window --key BackgroundNormal)"

  # What the user chooses in "Fonts" wins over all of the above.
  mkdir -p "${HOME}/.config/fontconfig"
  echo '<fontconfig><match target="pattern"><edit name="rgba" mode="assign"><const>none</const></edit></match></fontconfig>' >"${HOME}/.config/fontconfig/fonts.conf"
  check "the user can turn subpixels off" 5 "$(fc-match -f '%{rgba[0]}' sans-serif)"
  rm "${HOME}/.config/fontconfig/fonts.conf"
  env_script=/etc/xdg/plasma-workspace/env/text-rendering.sh
  subpixels() { (unset QSG_DISTANCEFIELD_ANTIALIASING && . "${env_script}" && echo "${QSG_DISTANCEFIELD_ANTIALIASING:-no}"); }
  check "default Qt variable" subpixel "$(subpixels)"
  kwriteconfig6 --file kdeglobals --group General --key XftSubPixel none
  check "Qt variable if the user turns subpixels off" no "$(subpixels)"
  kwriteconfig6 --file kdeglobals --group General --key XftSubPixel --delete
fi
/tmp/app/build/bin/plasmacenter --screenshot "distro-${scale}.png" kcm_kwinoptions
if [[ "${scale}" != 1 ]]; then
  QSG_DISTANCEFIELD_ANTIALIASING=gray /tmp/app/build/bin/plasmacenter --screenshot "distro-${scale}-gray.png" kcm_kwinoptions
fi
exit "${failed}"
