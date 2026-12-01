#pragma once
#include <stddef.h>
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n);
size_t strlen(const char *s);
char *strncpy(char *d, const char *s, size_t n);
char *strchr(const char *s, int c);
int strcmp(const char *a, const char *b);
