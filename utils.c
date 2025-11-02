#include "utils.h"
#include <string.h>
#include <stdio.h>

char* func_strdup(const char* str) {
    if (str == NULL) return NULL;
    
    size_t len = strlen(str) + 1;
    char* new_str = malloc(len);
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
    
    // First pass: get required length
    va_start(args, format);
    int length = vsnprintf(NULL, 0, format, args);
    va_end(args);
    
    if (length < 0) {
        return -1;
    }
    
    // Allocate memory
    *strp = malloc(length + 1);  // +1 for null terminator
    if (*strp == NULL) {
        return -1;
    }
    
    // Second pass: actually format the string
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
