#pragma once
#include <stddef.h>
int abs(int);
static inline char *getenv(const char *n) { (void)n; return 0; }
