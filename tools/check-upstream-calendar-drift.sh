#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Reviewed Cinnamon upstream drift monitor; no source downloads during ordinary builds.
set -euo pipefail
root=$(CDPATH='' cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
config="$root/tools/upstream-calendar-baseline.json"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
"${CXX:-c++}" -std=c++17 "$root/tools/watch.cpp" -o "$work/watch"
row=$("$work/watch" "$config" baseline)
IFS=$'\t' read -r repository reference baseline <<< "$row"
request() {
  local -a auth=()
  [[ -z "${GITHUB_TOKEN:-}" ]] || auth=(-H "Authorization: Bearer $GITHUB_TOKEN")
  curl --fail --silent --show-error --retry 3 --max-time 30 \
    -H 'User-Agent: calendar-upstream-drift' \
    -H 'Accept: application/vnd.github+json' \
    -H 'X-GitHub-Api-Version: 2022-11-28' \
    "${auth[@]}" "$1"
}
branch=$(request "https://api.github.com/repos/$repository/branches/$reference") || {
  echo 'Cannot certify Cinnamon calendar drift state: branch request failed' >&2; exit 1;
}
latest=$("$work/watch" "$config" branch <<< "$branch") || {
  echo 'Cannot certify Cinnamon calendar drift state: invalid branch response' >&2; exit 1;
}
if [[ "$latest" == "$baseline" ]]; then
  echo "Cinnamon calendar baseline is current at $baseline."
  exit 0
fi
compare=$(request "https://api.github.com/repos/$repository/compare/$baseline...$latest?per_page=100") || {
  echo 'Cannot certify Cinnamon calendar drift state: comparison request failed' >&2; exit 1;
}
"$work/watch" "$config" compare <<< "$compare" > "$work/changed" || {
  echo 'Cannot certify Cinnamon calendar drift state: invalid, truncated or 300-file API comparison' >&2; exit 1;
}
mapfile -t changed < "$work/changed"
if (("${#changed[@]}" == 0)); then
  echo "Cinnamon advanced from $baseline to $latest, with no watched calendar changes."
  exit 0
fi
echo 'Relevant upstream Cinnamon calendar drift detected. Review before advancing baseline:' >&2
printf '  %s\n' "${changed[@]}" >&2
printf 'Reviewed baseline: %s\nCurrent upstream:  %s\n' "$baseline" "$latest" >&2
exit 1
