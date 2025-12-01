#ifndef UTILS_H
#define UTILS_H

#include <stdlib.h>
#include <stdarg.h>

char *func_strdup(const char *str);
int func_asprintf(char **strp, const char *format, ...);

#endif
