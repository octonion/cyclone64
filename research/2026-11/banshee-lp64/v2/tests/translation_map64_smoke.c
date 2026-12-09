#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NMEMDEBUG 1
#define RPAGELOG 11
#define RPAGESIZE (1u << RPAGELOG)
typedef void *region;
struct translation { region reg; void **map; };
typedef struct translation *translation;
static void *rstralloc(region unused, size_t count) {
  (void)unused;
  void *ptr = malloc(count);
  assert(ptr);
  memset(ptr, 0xA5, count); /* test that radix code zero-initializes */
  return ptr;
}
#include "../patch/translation_map64.inc"

int main(void) {
  _Static_assert(sizeof(void *) == 8, "64-bit test only");
  struct translation t = {0};
  t.map = cyc64_translation_new_root(&t);
  assert(cyc64_translate_pointer(&t, NULL) == NULL);
  unsigned char storage[RPAGESIZE];
  static const uintptr_t pages[] = {
      0, 1, 511, 512, 513, 262143, 262144,
      ((uintptr_t)1 << 21),
      ((uintptr_t)1 << 32),
      ((uintptr_t)1 << 42),
      ((uintptr_t)1 << 52),
      (UINTPTR_MAX >> RPAGELOG)
  };
  for (unsigned i = 0; i < sizeof(pages)/sizeof(pages[0]); ++i) {
    uintptr_t p = (pages[i] << RPAGELOG) + (i % RPAGESIZE);
    assert(cyc64_translate_pointer(&t,(void *)p) == NULL || p == 0);
    cyc64_translation_set(&t, pages[i], storage);
    void *translated = cyc64_translate_pointer(&t,(void *)p);
    if (p == 0) assert(translated == NULL);
    else assert(translated == (void *)(storage + i % RPAGESIZE));
  }
  cyc64_translation_set(&t, pages[1], storage + 20);
  assert(cyc64_translate_pointer(&t,(void *)(pages[1] << RPAGELOG)) == storage + 20);
  assert(cyc64_translate_pointer(&t,(void *)((pages[1]+1) << RPAGELOG)) == NULL);
  puts("LP64 translation map smoke test: PASS");
  return 0;
}
