#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
for config in default RCPAIRS_ARRAY; do
  extra=""
  if [ "$config" = RCPAIRS_ARRAY ]; then extra="-DRCPAIRS_ARRAY"; fi
  "${CC:-cc}" -O1 -g -std=gnu11 -Wall -Wextra -Werror     -fsanitize=undefined $extra tests/page_map64_smoke.c -o "$tmpdir/check"
  "$tmpdir/check"
done
