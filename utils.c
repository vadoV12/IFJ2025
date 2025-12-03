// - - - ---------------- utils.c -------------------- - - -
// Projekt: Implementacia kompilatora pre jazyk IFJ25
// Autor: Filip Krajcovic (xkrajcf00)

/**
 * Pomocne utility funkcie pre pracu s retazcami
 *
 * Tento modul poskytuje nahradne implementacie funkcii strdup a asprintf,
 * ktore nie su sucastou standardu C99
 */

#include "utils.h"
#include <string.h>
#include <stdio.h>

char *func_strdup(const char *str) {
    if (str == NULL) return NULL;

    size_t len = strlen(str) + 1;
    char *new_str = malloc(len);
    if (new_str != NULL) {
        memcpy(new_str, str, len);
    }
    return new_str;
}

int func_asprintf(char **strp, const char *format, ...) {
    if (strp == NULL || format == NULL) {
        return -1;
    }

    va_list args;

    va_start(args, format);
    int length = vsnprintf(NULL, 0, format, args);
    va_end(args);

    if (length < 0) {
        return -1;
    }

    *strp = malloc(length + 1);
    if (*strp == NULL) {
        return -1;
    }

    va_start(args, format);
    int result = vsnprintf(*strp, length + 1, format, args);
    va_end(args);

    if (result < 0) {
        free(*strp);
        *strp = NULL;
        return -1;
    }

    return result;
}
