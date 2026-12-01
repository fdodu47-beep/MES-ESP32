#pragma once
#include <stdbool.h>

/* Werksklänge (plattformunabhängig, auch im PC-Test nutzbar) */
int         preset_factory_count(void);
const char *preset_factory_name(int index);
bool        preset_factory_apply(int index);   /* setzt alle Parameter der Engine */
