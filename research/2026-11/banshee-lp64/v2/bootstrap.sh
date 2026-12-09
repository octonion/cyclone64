#!/bin/sh
set -eu
cd "$(dirname "$0")"
commit=c19c449365671fa10acad6307a95ffffae86dc69
mkdir -p upstream
if [ ! -e upstream/cyclone/.git ]; then
  git clone https://github.com/TokTok/cyclone.git upstream/cyclone
fi
git -C upstream/cyclone checkout --detach "$commit"
if [ ! -e upstream/cyclone/library/banshee/rlib/page_map64.inc ]; then
  python3 patch/apply_stage1.py upstream/cyclone
fi
if [ ! -e upstream/cyclone/library/banshee/rlib/translation_map64.inc ]; then
  python3 patch/apply_stage2.py upstream/cyclone
fi
printf 'Platform: '; uname -m
printf 'Pointer model: '; getconf LONG_BIT || true
printf 'Compiler: '; ${CC:-cc} --version | head -1
make check-map
make -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" all
make check
