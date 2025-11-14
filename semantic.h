#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "parser.h"
#include "ast.h"
#include "symtable.h"
typedef enum {
    SEM_CHECK_OK,
    SEM_UNDEFINED_SYMBOL,
    SEM_PARAM_COUNT_MISMATCH, 
    SEM_TYPE_MISMATCH,
    SEM_INVALID_OPERATION
} SemanticError;

// Zmeňte deklaráciu:
DataType inferTypeFromExpression(Parser *p, Ast *expr);

SemanticError check_binary_operation(Parser *p, int op, Ast *left, Ast *right);
SemanticError check_assignment_operation(Parser *p, Symbol *targetDecl, Ast *source);
SemanticError check_getter_call(Parser *p, const char *getterName);
SemanticError check_setter_call(Parser *p, const char *setterName, int argCount);
SemanticError check_parameter_count(Parser *p, const char *funcName, int argCount);
SemanticError check_all_function_calls(Parser *p);
void semantic_print_error(SemanticError error, const char *details);

#endif
