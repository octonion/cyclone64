#!/usr/bin/env python3
"""Repair Banshee's SECOND 32-bit page map, for serialization translations.

Run only after apply_stage1.py, on pinned TokTok/cyclone commit. Fails closed.
"""
from pathlib import Path
import shutil
import sys


def one(s, before, after, label):
    n = s.count(before)
    if n != 1:
        raise RuntimeError(f'{label}: expected exactly one anchor, observed {n}')
    return s.replace(before, after, 1)


def patch(repo):
    d = Path(repo).resolve() / 'library/banshee/rlib'
    hpath, spath = d / 'regions.h', d / 'serialize.inc'
    src = Path(__file__).with_name('translation_map64.inc')
    dest = d / 'translation_map64.inc'
    if not (d / 'page_map64.inc').is_file():
        raise RuntimeError('apply_stage1.py must be run first')
    if dest.exists():
        raise RuntimeError('translation map already patched')
    h, s = hpath.read_text(), spath.read_text()
    before = ('#define TRANSLATEPOINTER(m, a) \\\n'
              '  ((*(m->map + (((unsigned int)a) >> SHIFT))) + '
              '(((unsigned int)a) & 0x00001FFF))')
    after = ('#if UINTPTR_MAX > UINT32_MAX\n'
             '#define TRANSLATEPOINTER(m, a) translate_pointer((m), (void *)(a))\n'
             '#else\n' + before + '\n#endif')
    h = one(h, before, after, 'regions.h TRANSLATEPOINTER')
    s = one(s,
        'inline void *translate_pointer(translation map, void *old_address) {\n'
        '#ifndef NMEMDEBUG',
        '#if UINTPTR_MAX > UINT32_MAX\n#include "translation_map64.inc"\n#endif\n\n'
        'void *translate_pointer(translation map, void *old_address) {\n'
        '#if UINTPTR_MAX > UINT32_MAX\n'
        '  return cyc64_translate_pointer(map, old_address);\n'
        '#else\n#ifndef NMEMDEBUG', 'serialize.inc translation prologue')
    s = one(s,
        '(((uintptr_t)old_address) & (((uintptr_t)0xFFFFFFFF) >> (32 - RPAGELOG)));\n}',
        '(((uintptr_t)old_address) & (((uintptr_t)0xFFFFFFFF) >> (32 - RPAGELOG)));\n'
        '#endif\n}', 'serialize.inc translation epilogue')
    before = ('      *(map->map + ((((uintptr_t)ps.old_address) + (num_pages * RPAGESIZE)) >> RPAGELOG)) =\n'
              '          (void *)(((char *)newpage) + (num_pages * RPAGESIZE));')
    after = ('#if UINTPTR_MAX > UINT32_MAX\n'
             '      cyc64_translation_set(map,\n'
             '          (((uintptr_t)ps.old_address) + (num_pages * RPAGESIZE)) >> RPAGELOG,\n'
             '          (void *)(((char *)newpage) + (num_pages * RPAGESIZE)));\n'
             '#else\n' + before + '\n#endif')
    s = one(s, before, after, 'serialize.inc translation population')
    s = one(s,
        '  t->map = (void **)rstralloc(t->reg, sizeof(void *) * (1u << (32 - RPAGELOG)));\n'
        '  return t;',
        '#if UINTPTR_MAX > UINT32_MAX\n'
        '  t->map = cyc64_translation_new_root(t);\n'
        '#else\n'
        '  t->map = (void **)rstralloc(t->reg, sizeof(void *) * (1u << (32 - RPAGELOG)));\n'
        '#endif\n'
        '  return t;', 'serialize.inc translation allocation')
    hpath.write_text(h)
    spath.write_text(s)
    shutil.copy2(src, dest)
    print('Applied 64-bit sparse serialization translation map')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: python3 patch/apply_stage2.py /path/to/cyclone')
    patch(sys.argv[1])
