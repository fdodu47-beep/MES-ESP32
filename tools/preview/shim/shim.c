/* Mini-libc für den WebAssembly-Build der Vorschau */
#include <stddef.h>
#include <stdint.h>
#include "string.h"
#include "stdlib.h"

void *memset(void *d, int c, size_t n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *p = d; const unsigned char *q = s;
    if (p < q) while (n--) *p++ = *q++;
    else { p += n; q += n; while (n--) *--p = *--q; }
    return d;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }

long strtol(const char *s, char **end, int base)
{
    (void)base;
    long v = 0; int neg = 0;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    if (end) *end = (char *)s;
    return neg ? -v : v;
}

/* einfacher Bump-Allocator (nur Initialisierung, kein free) */
extern unsigned char __heap_base;
static uintptr_t s_brk;
void *malloc(size_t n)
{
    if (!s_brk) s_brk = (uintptr_t)&__heap_base;
    uintptr_t p = (s_brk + 15) & ~(uintptr_t)15, end = p + n;
    uintptr_t have = __builtin_wasm_memory_size(0) * 65536u;
    if (end > have && __builtin_wasm_memory_grow(0, (end - have + 65535) / 65536) == (size_t)-1) return 0;
    s_brk = end;
    return (void *)p;
}
void *calloc(size_t n, size_t sz) { void *p = malloc(n * sz); if (p) memset(p, 0, n * sz); return p; }
void free(void *p) { (void)p; }
