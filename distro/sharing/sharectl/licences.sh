#!/usr/bin/env bash
# Writes the licences of the crates that end up inside sharectl. Fails if one does not bring its own.
#   licences.sh <build folder of cargo> <file> [options of cargo…]
set -euo pipefail
build="$1" out="$2"
shift 2
: >"${out}"
while read -r name version _; do
  version="${version#v}"
  [[ "${name}" != sharectl ]] || continue
  folder="/usr/share/cargo/registry/${name}-${version}"
  mapfile -t files < <(find "${folder}/" -maxdepth 1 \( -iname 'LICEN[SC]E*' -o -iname 'COPYING*' -o -iname 'COPYRIGHT*' \) -type f | sort)
  if ((${#files[@]} == 0)); then
    echo "${name} ${version} has no licence" >&2
    exit 1
  fi
  printf '==== %s %s: %s\n\n' "${name}" "${version}" "$(sed -n 's/^license = "\(.*\)"/\1/p' "${folder}/Cargo.toml" | head -1)" >>"${out}"
  for file in "${files[@]}"; do cat "${file}" && echo; done >>"${out}"
done < <(cargo tree --offline --quiet --manifest-path "${build}/Cargo.toml" --edges normal,no-proc-macro --prefix none --no-dedupe "$@" | sort -u)
