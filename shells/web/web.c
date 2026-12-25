/* The browser build. Nothing here but the two calls the compiler may make for itself, and room for sound and saves. */
#include "../../core/hohohorde.c"
void *memset(void *d, int c, __SIZE_TYPE__ n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
static short sound[8192];
static unsigned char kept[64];
short *web_sound(int n, int rate) { hh_sound(sound, n > 8192 ? 8192 : n, rate); return sound; }
unsigned char *web_kept(void) { return kept; }
