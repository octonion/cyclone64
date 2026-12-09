/* Sparse pointer-width-safe page-to-region map for Banshee.
 * Six radix levels of 9 bits cover the 53 page bits of a 64-bit
 * address with RPAGELOG == 11. Included by pages.inc on LP64 only.
 * Map mutations inherit the existing region allocator locking contract.
 */
#ifndef CYC_PAGE_MAP64_INC
#define CYC_PAGE_MAP64_INC
#include <stdint.h>
#include <stdlib.h>
#if UINTPTR_MAX <= UINT32_MAX
#error "64-bit page map requires pointers wider than 32 bits"
#endif
#define CYC64_BITS 9u
#define CYC64_SIZE (1u << CYC64_BITS)
#define CYC64_MASK (CYC64_SIZE - 1u)
#define CYC64_LEVELS 6u
_Static_assert(CYC64_LEVELS * CYC64_BITS >= 8u * sizeof(uintptr_t) - RPAGELOG,
               "insufficient radix levels for uintptr_t");
struct cyc64_node { void *child[CYC64_SIZE]; };
struct cyc64_leaf { regionid values[CYC64_SIZE]; };
static struct cyc64_node cyc64_root;

static void *cyc64_zalloc(size_t sz) {
  void *p = calloc(1, sz);
  if (p == NULL) {
    if (nomem_h) nomem_h();
    abort();
  }
  return p;
}
static regionid cyc64_default_regionid(void) {
#ifdef RCPAIRS_ARRAY
  return 0;
#else
  return &zeroregion;
#endif
}
static struct cyc64_leaf *cyc64_find_leaf(uintptr_t page, int create) {
  struct cyc64_node *node = &cyc64_root;
  unsigned level;
  for (level = CYC64_LEVELS - 1; level > 1; --level) {
    unsigned i = (unsigned)((page >> (CYC64_BITS * level)) & CYC64_MASK);
    if (!node->child[i]) {
      if (!create) return NULL;
      node->child[i] = cyc64_zalloc(sizeof(struct cyc64_node));
    }
    node = (struct cyc64_node *)node->child[i];
  }
  unsigned i = (unsigned)((page >> CYC64_BITS) & CYC64_MASK);
  if (!node->child[i] && create)
    node->child[i] = cyc64_zalloc(sizeof(struct cyc64_leaf));
  return (struct cyc64_leaf *)node->child[i];
}
static regionid cyc64_page_regionid_at_page(uintptr_t page) {
  struct cyc64_leaf *leaf = cyc64_find_leaf(page, 0);
  if (!leaf) return cyc64_default_regionid();
  regionid rid = leaf->values[page & CYC64_MASK];
#ifndef RCPAIRS_ARRAY
  if (!rid) return &zeroregion;
#endif
  return rid;
}
static void cyc64_set_page_regionid(uintptr_t page, regionid rid) {
  struct cyc64_leaf *leaf = cyc64_find_leaf(page, 1);
  leaf->values[page & CYC64_MASK] = rid;
}
regionid __rc_regionidof(const void *ptr) {
  return cyc64_page_regionid_at_page((uintptr_t)ptr >> RPAGELOG);
}
#endif
