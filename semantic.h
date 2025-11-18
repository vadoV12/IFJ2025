#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdio.h>
#include <string.h>
#include "error.h"
#include "parser.h"
#include "ast.h"

DataType inferTypeFromExpression(Parser *p, Ast *expr);

error_code check_binary_operation(Parser *p, int op, Ast *left, Ast *right);

error_code check_assignment_operation(Parser *p, const char *targetName, Ast *source);

error_code check_getter_call(Parser *p, const char *getterName);

error_code check_setter_call(Parser *p, const char *setterName, int argCount);

error_code check_parameter_count(Parser *p, const char *funcName, int argCount);

error_code check_all_function_calls(Parser *p);

void semantic_print_error(error_code error, const char *details);

#endif
