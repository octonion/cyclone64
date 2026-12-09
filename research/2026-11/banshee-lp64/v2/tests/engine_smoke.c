#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "banshee.h"
#include "term-sort.h"

int main(void) {
  _Static_assert(sizeof(void *) == 8, "Requires 64-bit pointers");
  engine_init();
  term_init();
  gen_e a = term_fresh("a");
  gen_e b = term_fresh("b");
  assert(a && b);
  assert(!term_eq(a, b));
  term_unify(NULL, NULL, a, b); /* Variable-variable; no constructor callback */
  assert(term_eq(a, b));
  puts("engine_smoke PASS");
  return 0;
}
