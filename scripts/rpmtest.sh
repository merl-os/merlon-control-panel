#!/usr/bin/env bash
# Checks the packages built by scripts/dev.sh rpm without installing anything on this computer:
# contents, licences, dependencies and conflicts with the system, and a real installation in a
# throwaway container. With --desktop it also opens the desktop with what they bring.
#
#   scripts/rpmtest.sh <folder> [--desktop]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
IMAGE="localhost/plasmacenter-devcontainer:f45"
mapfile -t rpms < <(find "${ROOT}/build/rpm/RPMS" -name '*.rpm' ! -name '*-debug*')
failed=0
check() { # check <what> <expected> <actual>
  if [[ "$2" == "$3" ]]; then echo "ok     $1"; else printf 'FAIL   %s: expected "%s", got:\n%s\n' "$1" "$2" "$3" && failed=1; fi
}
check "six packages" 6 "${#rpms[@]}"

payload="${OUT}/root"
rm -rf "${payload}" && mkdir -p "${payload}"
for rpm in "${rpms[@]}"; do (cd "${payload}" && rpm2cpio "${rpm}" | cpio -idm --quiet); done
list() { (cd "$1" && find . ! -type d ! -path './usr/share/licenses/*' ! -path './usr/lib/.build-id/*' | sort); }
check "they have everything dev.sh distro installs" "" "$(diff <(list "${ROOT}/build/distro-root") <(list "${payload}"))"

licenses() { # licenses <package> <expected files>
  check "$1 has the licence of what it includes" "$2" \
    "$(rpm -qpL "${ROOT}"/build/rpm/RPMS/*/"$1"-[0-9]*.rpm 2>/dev/null | sed 's|.*/||' | LC_ALL=C sort | xargs)"
}
licenses plasmacenter "LICENSE fluentui-system-icons.txt"
licenses plasmacenter-desktop "LICENSE fluentui-system-icons.txt"
licenses plasmacenter-defaults "LICENSE"
licenses plasmacenter-sharing "LICENSE sharectl-crates.txt"
licenses merlos-setup "LICENSE"
licenses selawik-fonts "LICENSE.txt"
check "fonts identical to the published ones" "" "$(cd "${payload}/usr/share/fonts/selawik" && sha256sum --quiet -c "${ROOT}/distro/selawik.sha256" 2>&1)"

# On a copy of the database of this computer, which may already have another version. Cascadia and wsdd are from Fedora and may be missing.
cp -rL "$(rpm --eval '%{_dbpath}')" "${OUT}/rpmdb"
check "dependencies and conflicts with this system" "" \
  "$(LC_ALL=C rpm -U --replacepkgs --test --ignoresize --nosignature --dbpath "${OUT}/rpmdb" "${rpms[@]}" 2>&1 | grep -vE '^error: Failed dependencies:|(cascadia-mono-fonts|wsdd) is needed' || true)"
rm -rf "${OUT}/rpmdb"

# Real installation, with its scripts, and removal. RPM requires a signature, and these have none.
check "install and remove in a container" "" "$(podman run --rm --network=none -v "${ROOT}/build/rpm/RPMS:/rpms:ro,z" "${IMAGE}" bash -c '
  rpm -i --nodeps --nosignature $(ls /rpms/*/*.rpm | grep -v -e -debug) 2>&1 | grep -vE "dconf: command not found|semanage_copy_dir_flags"
  rpm -V --nodeps plasmacenter plasmacenter-desktop plasmacenter-defaults plasmacenter-sharing merlos-setup selawik-fonts
  rpm -e plasmacenter plasmacenter-desktop plasmacenter-defaults plasmacenter-sharing merlos-setup selawik-fonts 2>&1 | grep -vE "dconf: command not found|semanage_copy_dir_flags"
  find / -xdev \( -iname "*plasmacenter*" -o -iname "*selawik*" -o -iname "*merlos*" \) -not -path "/proc/*" 2>/dev/null' || true)"

if [[ "${2:-}" == --desktop ]]; then
  SANDBOX_ROOT="${payload}" "${ROOT}/scripts/desktop.sh" "${OUT}/desktop"
fi
exit "${failed}"
