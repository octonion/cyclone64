/* LP64 replacement for Banshee's fixed-array serialization pointer map.
 * Each old 2KiB page maps to its new page address.  A 6-level sparse
 * radix table maps all bits of the 64-bit page number.
 * Region-allocated nodes are reclaimed by delete_translation().
 */
#ifndef CYC64_TRANSLATION_MAP_INC
#define CYC64_TRANSLATION_MAP_INC
#include <stdint.h>
#include <string.h>
#if UINTPTR_MAX <= UINT32_MAX
#error "translation_map64.inc requires LP64-style pointers"
#endif
#define CYC64_TRADIX_BITS 9u
#define CYC64_TRADIX_SIZE (1u << CYC64_TRADIX_BITS)
#define CYC64_TRADIX_MASK (CYC64_TRADIX_SIZE - 1u)
#define CYC64_TRADIX_LEVELS 6u
_Static_assert(CYC64_TRADIX_BITS * CYC64_TRADIX_LEVELS >=
               8u * sizeof(uintptr_t) - RPAGELOG,
               "insufficient radix levels for pointer translation");

static void **cyc64_translation_new_node(translation t) {
  void **node = (void **)rstralloc(t->reg,
                                  CYC64_TRADIX_SIZE * sizeof(void *));
  if (!node) abort();
  memset(node, 0, CYC64_TRADIX_SIZE * sizeof(void *));
  return node;
}

static void **cyc64_translation_new_root(translation t) {
  return cyc64_translation_new_node(t);
}

static void **cyc64_translation_slot(translation t, uintptr_t page,
                                    int create) {
  void **node = t->map;
  unsigned level;
  if (!node) return NULL;
  for (level = CYC64_TRADIX_LEVELS - 1; level > 0; --level) {
    unsigned i = (unsigned)((page >> (level * CYC64_TRADIX_BITS)) &
                            CYC64_TRADIX_MASK);
    if (!node[i]) {
      if (!create) return NULL;
      node[i] = cyc64_translation_new_node(t);
    }
    node = (void **)node[i];
  }
  return &node[page & CYC64_TRADIX_MASK];
}

static void cyc64_translation_set(translation t, uintptr_t old_page,
                                  void *new_page) {
  void **slot = cyc64_translation_slot(t, old_page, 1);
  if (!slot) abort();
  *slot = new_page;
}

static void *cyc64_translate_pointer(translation t, const void *old_ptr) {
  if (!old_ptr) return NULL;
  uintptr_t address = (uintptr_t)old_ptr;
  void **slot = cyc64_translation_slot(t, address >> RPAGELOG, 0);
  if (!slot || !*slot) {
#ifndef NMEMDEBUG
    fprintf(stderr, "Warning: The pointer %lx has no translation.\n",
            (unsigned long)address);
#endif
    return NULL;
  }
  return (char *)(*slot) + (address & ((1u << RPAGELOG) - 1u));
}
#endif /* CYC64_TRANSLATION_MAP_INC */
