#!/usr/bin/env bash
# Installs the packages built by scripts/dev.sh rpm on the Kinoite image, in a throwaway container, and
# checks that the app starts and the plugins load with the libraries of that version of Plasma. This is
# what CI runs. Needs the network.
#
#   scripts/kinoite.sh
#
# KINOITE_IMAGE=<image> tests with another one, such as that of the next Fedora.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${KINOITE_IMAGE:-quay.io/fedora-ostree-desktops/kinoite:45}"

podman run --rm -i --tmpfs /tmp:rw,size=1g -v "${ROOT}/build/rpm/RPMS:/rpms:ro,z" "${IMAGE}" bash -s <<'INSIDE'
set -euo pipefail
. /etc/os-release && echo "${PRETTY_NAME}"
mapfile -t rpms < <(find /rpms -name '*.rpm' ! -name '*-debug*')
((${#rpms[@]} == 5)) || { echo "FAIL   expected five packages, got ${#rpms[@]}: scripts/dev.sh rpm" >&2; exit 1; }
mapfile -t names < <(rpm -qp --nosignature --qf '%{NAME}\n' "${rpms[@]}")
# Fedora servers fail now and then while they are being updated: retry the index download, not the tests.
for _ in 1 2 3; do dnf makecache >/tmp/log 2>&1 && break || sleep 20; done
dnf install -y --setopt=install_weak_deps=False "${rpms[@]}" >/tmp/log 2>&1 || { cat /tmp/log; exit 1; }
rpm -V "${names[@]}"
echo "ok     installs: ${names[*]}"

failed=0
while read -r file; do
  # A missing library, or a function that this version of Plasma no longer has.
  if problems="$(ldd -r "${file}" 2>&1 | grep -E 'not found|undefined symbol')"; then
    printf 'FAIL   %s:\n%s\n' "${file}" "${problems}"
    failed=1
  else
    echo "ok     loads ${file}"
  fi
done < <(rpm -ql "${names[@]}" | grep -E '^/usr/(bin|libexec)/|\.so$')

# Without -q, which stops reading as soon as it finds it: semodule would then fail for not being able to write the rest.
if semodule --list-modules=full | grep '^200 plasmacenter_sharing ' >/dev/null; then
  echo "ok     SELinux lets the sign-in speak to the service that shares the folders"
else
  echo "FAIL   the SELinux module is not installed"
  grep -iE 'semodule|semanage|scriptlet' /tmp/log || true
  failed=1
fi

export HOME=/tmp/home XDG_RUNTIME_DIR=/tmp/run QT_QPA_PLATFORM=offscreen
mkdir -p "${HOME}" && mkdir -pm 700 "${XDG_RUNTIME_DIR}"
if ! modules="$(timeout 60 plasmacenter --list-modules 2>/tmp/log)" || [[ -z "${modules}" ]]; then
  echo "FAIL   the app does not start:"
  cat /tmp/log
  exit 1
fi
echo "ok     the app starts and finds $(wc -l <<<"${modules}") modules"
# A new Plasma module that has no place in sections.cpp yet: worth a warning, but not a failure.
grep -F '[unclassified]' <<<"${modules}" | sed 's/^/warn   /' || true
exit "${failed}"
INSIDE
