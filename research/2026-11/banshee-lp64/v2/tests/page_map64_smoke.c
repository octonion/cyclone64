#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define RPAGELOG 11
struct region { unsigned id; };
typedef struct region *region;
#ifdef RCPAIRS_ARRAY
typedef unsigned short regionid;
#else
typedef region regionid;
#endif
struct region zeroregion = {0};
typedef void (*nomem_handler)(void);
nomem_handler nomem_h = NULL;
#include "../patch/page_map64.inc"
int main(void) {
  _Static_assert(sizeof(void *) == 8, "64-bit test only");
  struct region a = {1}, b = {2};
#ifdef RCPAIRS_ARRAY
  regionid va = 1, vb = 2, v0 = 0;
  (void)a; (void)b;
#else
  regionid va = &a, vb = &b, v0 = &zeroregion;
#endif
  uintptr_t pages[] = {0, 1, 511, 512, 513, 262143, 262144,
                       (uintptr_t)1 << 21, (uintptr_t)1 << 32,
                       (uintptr_t)1 << 42, (uintptr_t)1 << 52,
                       UINTPTR_MAX >> RPAGELOG};
  unsigned n = sizeof(pages)/sizeof(pages[0]);
  for (unsigned i=0; i<n; ++i) assert(cyc64_page_regionid_at_page(pages[i]) == v0);
  for (unsigned i=0; i<n; ++i) cyc64_set_page_regionid(pages[i], (i&1) ? vb : va);
  for (unsigned i=0; i<n; ++i) assert(cyc64_page_regionid_at_page(pages[i]) == ((i&1) ? vb : va));
  cyc64_set_page_regionid(pages[7], va);
  assert(cyc64_page_regionid_at_page(pages[7]) == va);
  assert(cyc64_page_regionid_at_page(pages[7]+1) == v0);
  int local = 7;
  uintptr_t p = (uintptr_t)&local;
  assert(__rc_regionidof(&local) == v0);
  cyc64_set_page_regionid(p >> RPAGELOG, va);
  assert(__rc_regionidof(&local) == va);
  cyc64_set_page_regionid(p >> RPAGELOG, v0);
  assert(__rc_regionidof(&local) == v0);
  enum { N = 2048 };
  uintptr_t *all = malloc(N * sizeof(uintptr_t));
  assert(all);
  for (unsigned i=0; i<N; ++i) {
    all[i] = ((uintptr_t)i * UINT64_C(0x9e3779b97f4a7c15)) & (UINTPTR_MAX >> RPAGELOG);
    cyc64_set_page_regionid(all[i], va);
  }
  for (unsigned i=0; i<N; ++i) assert(cyc64_page_regionid_at_page(all[i]) == va);
  free(all);
  puts("LP64 sparse page map smoke test: PASS");
  return 0;
}
