#include <assert.h>
#include <stdio.h>
#include "banshee.h"
#include "term-sort.h"
#include "setif-sort.h"
#include "setst-sort.h"

int main(void) {
  engine_init();
  term_init();
  setif_init();
  setst_init();

  gen_e a = term_fresh("a"), b = term_fresh("b");
  assert(!term_eq(a,b));
  banshee_clock_tick();
  term_unify(NULL,NULL,a,b);
  assert(term_eq(a,b));
  banshee_rollback();
  assert(!term_eq(a,b));

  /* Constraints between variables; no constructor matching required. */
  gen_e x = setif_fresh("x"), y = setif_fresh("y");
  assert(setif_is_var(x) && setif_is_var(y));
  setif_inclusion(NULL,NULL,NULL,x,y);
  gen_e u = setst_fresh("u"), v = setst_fresh("v");
  assert(setst_is_var(u) && setst_is_var(v));
  setst_inclusion(NULL,NULL,u,v);
  puts("solver_smoke PASS");
  return 0;
}
