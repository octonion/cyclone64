#!/usr/bin/env python3
# Apply the first LP64 change to a clean TokTok/cyclone checkout.
# All replacements are verified before any file is written.
from pathlib import Path
import sys
import shutil

def repl(s, old, new, label):
    if s.count(old) != 1:
        raise RuntimeError(f'{label}: expected one exact source anchor, found {s.count(old)}')
    return s.replace(old, new, 1)

def apply(repo):
    repo = Path(repo).resolve()
    d = repo / 'library/banshee/rlib'
    paths = [d/'regions.h', d/'regions.c', d/'pages.inc']
    if not all(p.is_file() for p in paths):
        raise RuntimeError('not a supported Cyclone checkout')
    if (d/'page_map64.inc').exists():
        raise RuntimeError('page_map64.inc already exists; refusing overwrite')
    h, c, p = [x.read_text() for x in paths]

    h = repl(h, '#include "linkage.h"\n',
             '#include "linkage.h"\n#include <stdint.h>\n', 'regions.h includes')
    h = repl(h,
'''#if defined(__GNUC__) && defined(sparc)
extern regionid __rcregionmaparray[];
register regionid *__rcregionmap asm("%g6");
#else
extern regionid __rcregionmap[];
#endif''',
'''#if UINTPTR_MAX > UINT32_MAX
regionid __rc_regionidof(const void *ptr);
#elif defined(__GNUC__) && defined(sparc)
extern regionid __rcregionmaparray[];
register regionid *__rcregionmap asm("%g6");
#else
extern regionid __rcregionmap[];
#endif''', 'regions.h page map extern')
    h = repl(h,
             '#define regionidof(ptr) (__rcregionmap[(unsigned long)(ptr) >> RPAGELOG])',
'''#if UINTPTR_MAX > UINT32_MAX
#define regionidof(ptr) __rc_regionidof((ptr))
#else
#define regionidof(ptr) (__rcregionmap[(unsigned long)(ptr) >> RPAGELOG])
#endif''', 'regions.h lookup macro')

    start = p.find('#if defined(__GNUC__) && defined(sparc)\nregionid __rcregionmaparray[MAXPAGE];')
    end = p.find('\nvoid set_region(struct page *p, int npages, region r)', start)
    if start < 0 or end < 0:
        raise RuntimeError('pages.inc map layout does not match inspected source')
    original_map = p[start:end]
    lp64_map = '''#if UINTPTR_MAX > UINT32_MAX
#include "page_map64.inc"
#ifdef RCPAIRS_ARRAY
static void set_page_region(pageid pagenb, region r) {
  cyc64_set_page_regionid((uintptr_t)pagenb, r->id);
}
#define page_region(pagenb) (__rcregions[cyc64_page_regionid_at_page((uintptr_t)(pagenb))])
#else
static void set_page_region(pageid pagenb, region r) {
#ifdef DUPLICATES
  cyc64_set_page_regionid((uintptr_t)pagenb, r->base);
#else
  cyc64_set_page_regionid((uintptr_t)pagenb, r);
#endif
}
#define page_region(pagenb) (cyc64_page_regionid_at_page((uintptr_t)(pagenb)))
#endif
#else /* original 32-bit map */
'''
    p = p[:start] + lp64_map + original_map + '#endif /* LP64 sparse map */\n' + p[end:]

    c = repl(c, '#define MAXPAGE (1u << (32 - RPAGELOG))',
'''#if UINTPTR_MAX <= UINT32_MAX
#define MAXPAGE (1u << (32 - RPAGELOG))
#endif''', 'regions.c MAXPAGE')
    c = repl(c,
'''void region_init(void) {
  static int initialized = 0;
  int i;''',
'''void region_init(void) {
  static int initialized = 0;
#if UINTPTR_MAX <= UINT32_MAX
  int i;
#endif''', 'regions.c region_init')
    c = repl(c,
'''#if defined(__GNUC__) && defined(sparc)
  __rcregionmap = __rcregionmaparray;
#endif''',
'''#if UINTPTR_MAX <= UINT32_MAX && defined(__GNUC__) && defined(sparc)
  __rcregionmap = __rcregionmaparray;
#endif''', 'regions.c sparc init')
    c = repl(c,
'''#ifndef RCPAIRS_ARRAY
  for (i = 0; i < MAXPAGE; i++)
    __rcregionmap[i] = &zeroregion;
#endif''',
'''#if UINTPTR_MAX <= UINT32_MAX && !defined(RCPAIRS_ARRAY)
  for (i = 0; i < MAXPAGE; i++)
    __rcregionmap[i] = &zeroregion;
#endif''', 'regions.c zero init')
    c = repl(c,
'''static void printref(void *x) {
  if (x >= (void *)__rcregionmap && x < (void *)&__rcregionmap[MAXPAGE])
    return;''',
'''static void printref(void *x) {
#if UINTPTR_MAX <= UINT32_MAX
  if (x >= (void *)__rcregionmap && x < (void *)&__rcregionmap[MAXPAGE])
    return;
#endif''', 'regions.c debug')

    module = Path(__file__).with_name('page_map64.inc')
    if not module.is_file():
        raise RuntimeError('page_map64.inc missing from patch directory')
    for path, contents in zip(paths, [h,c,p]):
        path.write_text(contents)
    shutil.copy2(module, d/'page_map64.inc')
    print('Applied stage-1 Banshee LP64 radix-map change to', repo)

if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: python3 apply_stage1.py /path/to/cyclone')
    apply(sys.argv[1])
