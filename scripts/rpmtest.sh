#!/usr/bin/env bash
# Comprueba los paquetes que deja scripts/dev.sh rpm, sin instalar nada en este equipo:
# contenido, licencias, dependencias y conflictos con el sistema, y una instalación de verdad en
# un contenedor desechable. Con --desktop abre además el escritorio con lo que traen.
#
#   scripts/rpmtest.sh <carpeta> [--desktop]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
IMAGE="localhost/plasmacenter-devcontainer:f45"
mapfile -t rpms < <(find "${ROOT}/build/rpm/RPMS" -name '*.rpm' ! -name '*-debug*')
failed=0
check() { # check <qué> <esperado> <obtenido>
  if [[ "$2" == "$3" ]]; then echo "bien   $1"; else printf 'FALLO  %s: se esperaba «%s» y hay:\n%s\n' "$1" "$2" "$3" && failed=1; fi
}
check "cuatro paquetes" 4 "${#rpms[@]}"

payload="${OUT}/root"
rm -rf "${payload}" && mkdir -p "${payload}"
for rpm in "${rpms[@]}"; do (cd "${payload}" && rpm2cpio "${rpm}" | cpio -idm --quiet); done
list() { (cd "$1" && find . ! -type d ! -path './usr/share/licenses/*' ! -path './usr/lib/.build-id/*' | sort); }
check "llevan todo lo que instala dev.sh distro" "" "$(diff <(list "${ROOT}/build/distro-root") <(list "${payload}"))"

licenses() { # licenses <paquete> <ficheros esperados>
  check "$1 lleva la licencia de lo que incluye" "$2" \
    "$(rpm -qpL "${ROOT}"/build/rpm/RPMS/*/"$1"-[0-9]*.rpm 2>/dev/null | sed 's|.*/||' | LC_ALL=C sort | xargs)"
}
licenses plasmacenter "LICENSE fluentui-system-icons.txt"
licenses plasmacenter-desktop "LICENSE fluentui-system-icons.txt"
licenses plasmacenter-defaults "LICENSE"
licenses selawik-fonts "LICENSE.txt"
check "fuentes idénticas a las publicadas" "" "$(cd "${payload}/usr/share/fonts/selawik" && sha256sum --quiet -c "${ROOT}/distro/selawik.sha256" 2>&1)"

# Sobre una copia de la base de datos de este equipo, que puede tener ya otra versión. Cascadia es de Fedora y puede faltar.
cp -rL "$(rpm --eval '%{_dbpath}')" "${OUT}/rpmdb"
check "dependencias y conflictos con este sistema" "" \
  "$(LC_ALL=C rpm -U --replacepkgs --test --ignoresize --nosignature --dbpath "${OUT}/rpmdb" "${rpms[@]}" 2>&1 | grep -vE '^error: Failed dependencies:|cascadia-mono-fonts is needed' || true)"
rm -rf "${OUT}/rpmdb"

# Instalación real, con sus guiones, y desinstalación. RPM exige firma, y estos no la llevan.
check "instalar y quitar en un contenedor" "" "$(podman run --rm --network=none -v "${ROOT}/build/rpm/RPMS:/rpms:ro,z" "${IMAGE}" bash -c '
  rpm -i --nodeps --nosignature $(ls /rpms/*/*.rpm | grep -v -e -debug) 2>&1 | grep -v "dconf: command not found"
  rpm -V --nodeps plasmacenter plasmacenter-desktop plasmacenter-defaults selawik-fonts
  rpm -e plasmacenter plasmacenter-desktop plasmacenter-defaults selawik-fonts 2>&1 | grep -v "dconf: command not found"
  find / -xdev \( -iname "*plasmacenter*" -o -iname "*selawik*" \) -not -path "/proc/*" 2>/dev/null' || true)"

if [[ "${2:-}" == --desktop ]]; then
  SANDBOX_ROOT="${payload}" "${ROOT}/scripts/desktop.sh" "${OUT}/desktop"
fi
exit "${failed}"
