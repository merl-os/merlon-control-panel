#!/usr/bin/env bash
# Comprueba los valores de serie de la distribución (lo que deja scripts/dev.sh distro) en la
# sesión desechable de sandbox.sh: piezas del tema, licencias de fuentes e iconos, qué fuente
# sale para cada nombre y si el texto se suaviza por subpíxeles, con la escala normal y con una
# fraccionaria. Deja las capturas en la carpeta indicada.
#
#   scripts/distro.sh <carpeta>
set -euo pipefail

failed=0
check() { # check <qué> <esperado> <obtenido>
  if [[ "$2" == "$3" ]]; then echo "bien   $1: $3"; else echo "FALLO  $1: «$3», se esperaba «$2»" && failed=1; fi
}

if [[ "${1:-}" != "--inside" ]]; then
  ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
  mkdir -p "$1"

  # La licencia OFL exige repartir cada fuente con su aviso y su texto, y no llamar igual a una
  # versión modificada: las incluidas tienen que ser, byte a byte, las publicadas.
  for folder in "${ROOT}"/distro/rootfs/usr/share/fonts/*/; do
    name="$(basename "${folder}")"
    check "licencia de ${name}" 1 "$(grep -c 'SIL OPEN FONT LICENSE Version 1.1' "${folder}/LICENSE.txt")"
    check "${name} sin modificar" "" "$(cd "${folder}" && sha256sum --quiet -c "${ROOT}/distro/${name}.sha256" 2>&1)"
    check "${name}, ficheros de más o de menos" "" "$(diff <(awk '{print $2}' "${ROOT}/distro/${name}.sha256" | sort) <(cd "${folder}" && printf '%s\n' * | sort))"
  done

  # Los temas globales solo pueden nombrar cosas que existan.
  share="${ROOT}/build/distro-root/usr/share"
  for theme in light dark; do
    defaults="${share}/plasma/look-and-feel/org.plasmacenter.${theme}/contents/defaults"
    value() { sed -n "s/^$1=//p" "${defaults}" | tail -n "${2:-1}" | head -1; }
    exists() { [[ -e "${share}/$1" || -e "/usr/share/$1" ]] && echo sí || echo "no: $1"; }
    check "tema ${theme}: colores" sí "$(exists "color-schemes/$(value ColorScheme).colors")"
    check "tema ${theme}: iconos" sí "$(exists "icons/$(sed -n '/Icons/,/^$/s/^Theme=//p' "${defaults}")/index.theme")"
    check "tema ${theme}: puntero" sí "$(exists "icons/$(value cursorTheme)/cursors")"
    check "tema ${theme}: fondo" sí "$(exists "wallpapers/$(value Image)/contents/images")"
    check "tema ${theme}: estilo de Plasma" sí "$(exists "plasma/desktoptheme/$(value name)/metadata.json")"
  done
  check "iconos sin enlaces rotos" "" "$(find "${share}/icons" -xtype l | head -3)"
  check "licencia de los iconos" 3 "$(cat "${share}"/icons/PlasmaCenter*/LICENSE "${ROOT}/src/app/icons/LICENSE" | grep -c 'Permission is hereby granted, free of charge')"

  for scale in 1 1.7; do
    SANDBOX_DISTRO=1 SANDBOX_SCALE="${scale}" SANDBOX_WIDTH=2400 \
      "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "$1" /tmp/app/scripts/distro.sh --inside "${scale}" >"$1/${scale}.log" 2>&1 &
    jobs+=($!)
  done
  for job in "${jobs[@]}"; do wait "${job}" || failed=1; done
  grep -hE '^(bien|FALLO) ' "$1/1.log" "$1/1.7.log" || true
  # El nombre de la cuenta es gris sobre gris: solo tiene píxeles de color si hay subpíxeles.
  coloured() { # coloured <captura> <escala>
    magick "$1" -alpha off -crop "$(awk -v s="$2" 'BEGIN { printf "%dx%d+%d+%d", 130*s, 36*s, 82*s, 68*s }')" +repage \
      -separate \( -clone 0-2 -evaluate-sequence max \) \( -clone 0-2 -evaluate-sequence min \) \
      -delete 0-2 -compose difference -composite -threshold 5% -format '%[fx:round(mean*w*h)]' info:
  }
  for scale in 1 1.7; do
    count="$(coloured "$1/distro-${scale}.png" "${scale}")"
    check "texto con subpíxeles a escala ${scale}" sí "$( ((count > 100)) && echo sí || echo "no (${count} píxeles)")"
  done
  # Si esto falla, lo que se mide arriba no es el texto.
  check "píxeles de color sin subpíxeles" 0 "$(coloured "$1/distro-1.7-gray.png" 1.7)"
  exit "${failed}"
fi

scale="$2"
if [[ "${scale}" == 1 ]]; then
  # De cada propiedad, que es una lista, solo cuenta el primer valor.
  family() { fc-match -f '%{family[0]}' "$1"; }
  check "sans-serif" Selawik "$(family sans-serif)"
  check "system-ui" Selawik "$(family system-ui)"
  check "monospace" "Cascadia Mono" "$(family monospace)"
  check "Segoe UI" Selawik "$(family 'Segoe UI')"
  check "Segoe UI Variable" Selawik "$(family 'Segoe UI Variable')"
  check "Segoe UI Semibold" Semibold "$(fc-match -f '%{style[0]}' 'Segoe UI Semibold')"
  check "Consolas" "Cascadia Mono" "$(family Consolas)"
  check "cirílico" "Noto Sans" "$(family 'Selawik:charset=0436')"
  check "emoji" "Noto Color Emoji" "$(family emoji)"
  check "serif" "Noto Serif" "$(family serif)"
  check "negrita" Bold "$(fc-match -f '%{style[0]}' 'Selawik:bold')"
  check "suavizado" "rgba=1 hintstyle=1 lcdfilter=1" "$(fc-match -f 'rgba=%{rgba[0]} hintstyle=%{hintstyle[0]} lcdfilter=%{lcdfilter[0]}' sans-serif)"
  check "fuente de Plasma" "Selawik,10.5" "$(kreadconfig6 --file kdeglobals --group General --key font | cut -d, -f1,2)"

  gdbus wait --session --timeout 30 org.kde.KWin
  check "KWin usa nuestra decoración" org.plasmacenter.decoration \
    "$(gdbus call --session --dest org.kde.KWin --object-path /KWin --method org.kde.KWin.supportInformation | grep -oE 'Plugin: org\.[a-z.]+' | head -1 | cut -d' ' -f2)"
  check "colores del tema aplicados" "243,243,243" "$(kreadconfig6 --file kdeglobals --group Colors:Window --key BackgroundNormal)"

  # Lo que elija el usuario en «Fuentes» manda sobre todo lo anterior.
  mkdir -p "${HOME}/.config/fontconfig"
  echo '<fontconfig><match target="pattern"><edit name="rgba" mode="assign"><const>none</const></edit></match></fontconfig>' >"${HOME}/.config/fontconfig/fonts.conf"
  check "el usuario puede quitar los subpíxeles" 5 "$(fc-match -f '%{rgba[0]}' sans-serif)"
  rm "${HOME}/.config/fontconfig/fonts.conf"
  env_script=/etc/xdg/plasma-workspace/env/text-rendering.sh
  subpixels() { (unset QSG_DISTANCEFIELD_ANTIALIASING && . "${env_script}" && echo "${QSG_DISTANCEFIELD_ANTIALIASING:-no}"); }
  check "variable de Qt de serie" subpixel "$(subpixels)"
  kwriteconfig6 --file kdeglobals --group General --key XftSubPixel none
  check "variable de Qt si el usuario quita los subpíxeles" no "$(subpixels)"
  kwriteconfig6 --file kdeglobals --group General --key XftSubPixel --delete
fi
/tmp/app/build/bin/plasmacenter --screenshot "distro-${scale}.png" kcm_kwinoptions
if [[ "${scale}" != 1 ]]; then
  QSG_DISTANCEFIELD_ANTIALIASING=gray /tmp/app/build/bin/plasmacenter --screenshot "distro-${scale}-gray.png" kcm_kwinoptions
fi
exit "${failed}"
