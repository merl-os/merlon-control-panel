#!/usr/bin/env bash
# Runs realmodulestest with the modules installed on this computer, inside the throwaway session of
# sandbox.sh: opening a module must not write anything, and changes are saved right away.
# Each case has its own process, $HOME and D-Bus, and leaves its log in the folder.
#
#   scripts/realmodules.sh <folder>
set -euo pipefail

if [[ "${1:-}" != "--inside" ]]; then
  OUT="$1"
  mkdir -p "${OUT}"
  find "${OUT}" -maxdepth 1 \( -name '*.case.log' -o -name failed.txt \) -delete
  "$(dirname "${BASH_SOURCE[0]}")/sandbox.sh" "${OUT}" /tmp/app/scripts/realmodules.sh --inside
  if [[ -s "${OUT}/failed.txt" ]]; then
    echo "Cases with failures:" && cat "${OUT}/failed.txt"
    exit 1
  fi
  echo "No failures: $(find "${OUT}" -name '*.case.log' | wc -l) cases"
  exit 0
fi

export TEST=/tmp/app/build/bin/realmodulestest
# The activity service writes its settings the first time it starts. Let it do so now, and not
# while we look at what each module writes; the cases copy the result.
/usr/libexec/kactivitymanagerd >/dev/null 2>&1 &
for _ in {1..60}; do [[ -s "${HOME}/.config/kactivitymanagerdrc" ]] && break; sleep 0.25; done
[[ -s "${HOME}/.config/kactivitymanagerdrc" ]] || echo "The activity service did not start" >>failed.txt
run_case() {
  local name="${1//[^[:alnum:]_-]/_}"
  export HOME="${HOME}/${name}"
  mkdir -p "${HOME}" && cp -r "${HOME}/../.config" "${HOME}/"
  DBUS_SESSION_BUS_ADDRESS="$(/tmp/app/build/tools/dbus-daemon --session --fork --print-address)"
  export DBUS_SESSION_BUS_ADDRESS
  if ! timeout 40 "${TEST}" "$1" >"${name}.case.log" 2>&1; then
    grep -hE -A1 '^FAIL' "${name}.case.log" >>failed.txt || echo "$1: closed by itself" >>failed.txt
  fi
}
export -f run_case
"${TEST}" -datatags 2>/dev/null | sed -E 's/^[^ ]+ ([^ ]+) ?/\1:/; s/:$//' |
  xargs -d '\n' -P "${JOBS:-14}" -I{} bash -c 'run_case "$1"' _ {}
