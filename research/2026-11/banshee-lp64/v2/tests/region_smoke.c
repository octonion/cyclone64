#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "regions.h"

int main(void) {
  _Static_assert(sizeof(void *) == 8, "Requires 64-bit pointers");
  _Static_assert(sizeof(uintptr_t) == sizeof(void *), "uintptr_t needed");
  region_init();
  assert(permanent != NULL);
  region r = newregion();
  assert(r != NULL);
  for (size_t i = 1; i <= 1024; ++i) {
    unsigned char *p = rarrayalloc(r, i, unsigned char);
    assert(p != NULL);
    assert(regionof(p) == r);
    memset(p, (unsigned char)i, i);
    assert(p[i-1] == (unsigned char)i);
  }
  char *s = rstrdup(r, "banshee-lp64");
  assert(strcmp(s,"banshee-lp64") == 0);
  assert(regionof(s) == r);
  deleteregion(r);
  puts("region_smoke PASS");
  return 0;
}
