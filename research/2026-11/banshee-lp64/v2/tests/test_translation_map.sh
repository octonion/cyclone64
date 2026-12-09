#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
"${CC:-cc}" -O1 -g -std=gnu11 -Wall -Wextra -Werror -fsanitize=undefined \
  tests/translation_map64_smoke.c -o "$tmpdir/check"
"$tmpdir/check"
