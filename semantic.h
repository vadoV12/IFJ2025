#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "parser.h"

typedef enum {
    SEM_CHECK_OK = 0,
    SEM_UNDEFINED_SYMBOL,
    SEM_PARAM_COUNT_MISMATCH,
    SEM_REDEFINITION_ERROR
} SemanticError;

// Funkcie pre kontrolu volaní funkcií
SemanticError check_function_call(Parser *p, const char *funcName, int argCount, int line);
SemanticError check_all_function_calls(Parser *p);

// Nová funkcia pre kontrolu parametrov
SemanticError check_parameter_count(Parser *p, const char *funcName, int argCount);

void semantic_print_error(SemanticError error, const char *details);

#endif
