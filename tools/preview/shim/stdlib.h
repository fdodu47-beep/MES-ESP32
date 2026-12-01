#pragma once
#include <stddef.h>
void *calloc(size_t n, size_t sz);
void *malloc(size_t n);
void free(void *p);
long strtol(const char *s, char **end, int base);
static inline int abs(int x) { return x < 0 ? -x : x; }
