// Semanticka analyza
// Auto Filip krajcovic ~ xkrajcf00

#include <stdio.h>
#include <string.h>
#include "semantic.h"
#include "ast.h"

static Symbol* find_symbol(Parser *p, const char *name) {
    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->name && strcmp(current->name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static Symbol* find_function_with_params(Parser *p, const char *name, int argCount) {
    Symbol *getter = NULL;
    Symbol *setter = NULL;
    Symbol *function = NULL;
    
    Symbol *current = p->symbolTable.symbols;
    
    while (current != NULL) {
        if (current->name && strcmp(current->name, name) == 0) {
            if (current->symType == SYM_GETTER) {
                getter = current;
            } else if (current->symType == SYM_SETTER) {
                setter = current;
            } else if ((current->symType == SYM_FUNCTION || current->symType == SYM_BUILTIN) &&
                       current->paramCount == argCount) {
                function = current;
            }
        }
        current = current->next;
    }
    
    if (argCount == 0 && getter) {
        //printf("SEMANTIC: Found getter '%s' for 0 arguments\n", name);
        return getter;
    }
    
    if (argCount == 1 && setter) {
        //printf("SEMANTIC: Found setter '%s' for 1 argument\n", name);
        return setter;
    }
    
    if (function) {
        //printf("SEMANTIC: Found function '%s' with %d parameters\n", name, argCount);
        return function;
    }
    
    return NULL;
}

DataType inferTypeFromExpression(Parser *p, Ast *expr) {
        //printf("DEBUG: inferTypeFromExpression START, expr=%p\n", (void*)expr);
    if (expr == NULL) {
        //printf("DEBUG: inferTypeFromExpression - NULL expr\n");
        return TYPE_NULL;
    }
    
    if (p == NULL) {
        //printf("DEBUG: inferTypeFromExpression - NULL parser\n");
        return TYPE_DYNAMIC;
    }
    //printf("DEBUG: inferTypeFromExpression - expr type: %d\n", expr->type);
    switch (expr->type) {
        case AST_EX_NUM:
            return TYPE_NUM;
            
        case AST_EX_STRING:
            if (expr->ast.ex_string.value == NULL) {
                printf("SEMANTIC WARNING: String expression has NULL value\n");
            }
            return TYPE_STRING;
            
        case AST_EX_NULL:
            return TYPE_NULL;
            
        case AST_EX_BOOL:
            return TYPE_BOOL;
            
        case AST_EX_ID: {
            // OPRAVENÉ: declaration je teraz ukazovateľ na Symbol
            Symbol *decl = expr->ast.ex_id.declaration;
            if (decl == NULL) {
                return TYPE_DYNAMIC;
            }
            
            // Priamo použiť declaration symbol
            if (decl->symType == SYM_VARIABLE || decl->symType == SYM_PARAMETER) {
                if (decl->dataType != TYPE_UNKNOWN) {
                    return decl->dataType;
                }
            }
            
            return TYPE_DYNAMIC;
        }
            
        case AST_EX_GID: {
            // OPRAVENÉ: declaration je teraz ukazovateľ na Symbol
            Symbol *decl = expr->ast.ex_gid.declaration;
            if (decl == NULL) {
                return TYPE_DYNAMIC;
            }
            
            // Priamo použiť declaration symbol
            if (decl->symType == SYM_VARIABLE && decl->isGlobal) {
                if (decl->dataType != TYPE_UNKNOWN) {
                    return decl->dataType;
                }
            }
            
            return TYPE_DYNAMIC;
        }
            
        case AST_EX_FUNC_CALL: {
            if (expr->ast.ex_func_call.name) {
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if ((current->symType == SYM_FUNCTION || 
                         current->symType == SYM_BUILTIN ||
                         current->symType == SYM_GETTER) && 
                        current->name && 
                        strcmp(current->name, expr->ast.ex_func_call.name) == 0) {
                        
                        return current->dataType;
                    }
                    current = current->next;
                }
                
                // Built-in functions type inference
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.write") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "write") == 0) {
                    return TYPE_NULL;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.read_str") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "read_str") == 0) {
                    return TYPE_STRING;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.read_num") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "read_num") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.floor") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "floor") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.length") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "length") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.strcmp") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "strcmp") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.ord") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "ord") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.str") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "str") == 0) {
                    return TYPE_STRING;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.substring") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "substring") == 0) {
                    return TYPE_STRING;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.chr") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "chr") == 0) {
                    return TYPE_STRING;
                }
            }
            return TYPE_DYNAMIC;
        }
            
        case AST_EX_BINOP:
            if (expr->ast.ex_binop.left == NULL || expr->ast.ex_binop.right == NULL) {
                return TYPE_UNKNOWN;
            }
            
            DataType leftType = inferTypeFromExpression(p, expr->ast.ex_binop.left);
            DataType rightType = inferTypeFromExpression(p, expr->ast.ex_binop.right);
                    
            switch (expr->ast.ex_binop.op) {
                case TOKEN_PLUS: {
                    // STRING + STRING = STRING (concatenation)
                    if (leftType == TYPE_STRING && rightType == TYPE_STRING) {
                        return TYPE_STRING;
                    }
                    // NUM + NUM = NUM
                    if (leftType == TYPE_NUM && rightType == TYPE_NUM) {
                        return TYPE_NUM;
                    }
                    // Dynamic types or mixed types - return dynamic
                    return TYPE_DYNAMIC;
                }
                case TOKEN_MUL: {
                    // STRING * NUM = STRING (iteration)
                    if (leftType == TYPE_STRING && rightType == TYPE_NUM) {
                        return TYPE_STRING;
                    }
                    // NUM * NUM = NUM
                    if (leftType == TYPE_NUM && rightType == TYPE_NUM) {
                        return TYPE_NUM;
                    }
                    return TYPE_DYNAMIC;
                }
                case TOKEN_MINUS:
                case TOKEN_DIV:
                    // Arithmetic operations result in NUM
                    return TYPE_NUM;
                    
                case TOKEN_EQ:
                case TOKEN_NEQ:
                case TOKEN_LT:
                case TOKEN_LE:
                case TOKEN_GT:
                case TOKEN_GE:
                case TOKEN_KW_IS:
                    return TYPE_BOOL;
                    
                default:
                    return TYPE_UNKNOWN;
            }
            
        default:
            return TYPE_DYNAMIC;
    }
}

static bool is_numeric_type(DataType type) {
    return (type == TYPE_NUM || type == TYPE_DYNAMIC);
}

static bool is_string_type(DataType type) {
    return (type == TYPE_STRING || type == TYPE_DYNAMIC);
}

static bool is_bool_type(DataType type) {
    return (type == TYPE_BOOL || type == TYPE_DYNAMIC);
}

static bool types_compatible(DataType type1, DataType type2) {
    if (type1 == TYPE_DYNAMIC || type2 == TYPE_DYNAMIC) {
        return true;
    }
    return type1 == type2;
}

SemanticError check_binary_operation(Parser *p, int op, Ast *left, Ast *right) {
    if (left == NULL || right == NULL) {
        return SEM_INVALID_OPERATION;
    }
    
    DataType leftType = inferTypeFromExpression(p, left);
    DataType rightType = inferTypeFromExpression(p, right);
    
    // Dynamic types always pass
    if (leftType == TYPE_DYNAMIC || rightType == TYPE_DYNAMIC) {
        return SEM_CHECK_OK;
    }
    
    // Arithmetic operations
    if (op == TOKEN_PLUS) {
        // NUM + NUM or STRING + STRING
        if ((is_numeric_type(leftType) && is_numeric_type(rightType)) ||
            (is_string_type(leftType) && is_string_type(rightType))) {
            return SEM_CHECK_OK;
        }
        return SEM_TYPE_MISMATCH;
    }
    
    if (op == TOKEN_MUL) {
        // NUM * NUM or STRING * NUM
        if ((is_numeric_type(leftType) && is_numeric_type(rightType)) ||
            (is_string_type(leftType) && is_numeric_type(rightType))) {
            return SEM_CHECK_OK;
        }
        return SEM_TYPE_MISMATCH;
    }
    
    if (op == TOKEN_MINUS || op == TOKEN_DIV) {
        // NUM - NUM or NUM / NUM
        if (is_numeric_type(leftType) && is_numeric_type(rightType)) {
            return SEM_CHECK_OK;
        }
        return SEM_TYPE_MISMATCH;
    }
    
    // Comparison operations
    if (op == TOKEN_EQ || op == TOKEN_NEQ) {
        // Can compare any types (dynamic language)
        return SEM_CHECK_OK;
    }
    
    // Relational operators for numbers and strings
    if (op == TOKEN_LT || op == TOKEN_LE || op == TOKEN_GT || op == TOKEN_GE) {
        if ((is_numeric_type(leftType) && is_numeric_type(rightType)) ||
            (is_string_type(leftType) && is_string_type(rightType))) {
            return SEM_CHECK_OK;
        }
        
        //printf("SEMANTIC: Operators <,<=,>,>= require NUM types, got %d and %d\n", leftType, rightType);
        return SEM_TYPE_MISMATCH;
    }
    
    // Type check operator 'is'
    if (op == TOKEN_KW_IS) {
        if (right && right->type == AST_EX_TYPE) {
            return SEM_CHECK_OK;
        }
        //printf("SEMANTIC: Right operand of 'is' must be a type\n");
        return SEM_INVALID_OPERATION;
    }
    
    return SEM_CHECK_OK;
}

SemanticError check_assignment_operation(Parser *p, Symbol *targetDecl, Ast *source) {
    if (source == NULL) {
        return SEM_CHECK_OK;
    }
    
    // Allow function calls as source (dynamic types)
    if (source && source->type == AST_EX_FUNC_CALL) {
        return SEM_CHECK_OK;
    }
    
    DataType sourceType = inferTypeFromExpression(p, source);
    
    if (sourceType == TYPE_UNKNOWN) {
        //printf("SEMANTIC: Cannot assign unknown type\n");
        return SEM_TYPE_MISMATCH;
    }
    
    if (targetDecl == NULL) {
        return SEM_CHECK_OK;
    }
    
    DataType targetType = targetDecl->dataType;
    
    targetDecl->dataType = sourceType;
    
    if (targetType != TYPE_UNKNOWN && targetType != sourceType && targetType != TYPE_DYNAMIC) {
        //printf("SEMANTIC: Variable '%s' type changed from %d to %d (dynamic typing)\n", 
               //targetDecl->name, targetType, sourceType);
    }
    
    return SEM_CHECK_OK;
}

SemanticError check_parameter_count(Parser *p, const char *funcName, int argCount) {
    Symbol *matchingFunc = find_function_with_params(p, funcName, argCount);
    
    if (matchingFunc != NULL) {
        return SEM_CHECK_OK;
    }
    
    //printf("SEMANTIC: No matching function/getter/setter '%s' with %d arguments\n", funcName, argCount);
    
    // Check if function exists at all
    Symbol *current = p->symbolTable.symbols;
    bool foundAny = false;
    
    while (current != NULL) {
        if (current->name && strcmp(current->name, funcName) == 0) {
            foundAny = true;
            break;
        }
        current = current->next;
    }
    
    if (!foundAny) {
        return SEM_UNDEFINED_SYMBOL;
    }
    
    return SEM_PARAM_COUNT_MISMATCH;
}

static SemanticError check_ast_node(Parser *p, Ast *node) {
    //printf("DEBUG: check_ast_node START, node=%p, type=%d\n", (void*)node, node ? node->type : -1);
    
    if (node == NULL) {
        //printf("DEBUG: check_ast_node - node is NULL, returning OK\n");
        return SEM_CHECK_OK;
    }
    
    if (p == NULL) {
        //printf("DEBUG: check_ast_node - parser is NULL, returning error\n");
        return SEM_INVALID_OPERATION;
    }
    //printf("DEBUG: check_ast_node - processing node type: %d\n", node->type);
    
    switch (node->type) {
        case AST_EX_BINOP: {
            SemanticError result = check_binary_operation(p, 
                node->ast.ex_binop.op, 
                node->ast.ex_binop.left, 
                node->ast.ex_binop.right);
            //printf("DEBUG: After check_binary_operation, result=%d\n", result);
            if (result != SEM_CHECK_OK) {
                return result;
            }
            
            SemanticError leftResult = check_ast_node(p, node->ast.ex_binop.left);
            //printf("DEBUG: After left check, result=%d\n", leftResult);
            if (leftResult != SEM_CHECK_OK) return leftResult;
            
            SemanticError rightResult = check_ast_node(p, node->ast.ex_binop.right);
            //printf("DEBUG: After right check, result=%d\n", rightResult);
            if (rightResult != SEM_CHECK_OK) return rightResult;
            break;
        }
        
        case AST_ST_ASSIGN: {
            SemanticError result = check_assignment_operation(p, 
                node->ast.st_assign.declaration,
                node->ast.st_assign.ex);
            //printf("DEBUG: After check_assignment_operation, result=%d\n", result);
            
            if (result != SEM_CHECK_OK) {
                return result;
            }
            
            return check_ast_node(p, node->ast.st_assign.ex);
        }
        
        case AST_ST_EX:
            //printf("DEBUG: Processing AST_ST_EX\n");
            return check_ast_node(p, node->ast.st_ex.ex);
        
        case AST_BLOCK:
            for (AstList *stmt = node->ast.block.statements; stmt != NULL; stmt = stmt->next) {
                SemanticError stmtResult = check_ast_node(p, stmt->node);
                if (stmtResult != SEM_CHECK_OK) return stmtResult;
            }
            break;
            
        case AST_FUNC:
            return check_ast_node(p, node->ast.func.body);
            
        case AST_GETTER:
            return check_ast_node(p, node->ast.getter.body);
            
        case AST_SETTER:
            return check_ast_node(p, node->ast.setter.body);
            
        case AST_PROGRAM:
            for (AstList *func = node->ast.program.functions; func != NULL; func = func->next) {
                SemanticError funcResult = check_ast_node(p, func->node);
                if (funcResult != SEM_CHECK_OK) return funcResult;
            }
            break;
            
        case AST_ST_IF:
            check_ast_node(p, node->ast.st_if.condition);
            check_ast_node(p, node->ast.st_if.ifBlock);
            if (node->ast.st_if.elseBlock) {
                check_ast_node(p, node->ast.st_if.elseBlock);
            }
            break;
            
        case AST_ST_WHILE:
            check_ast_node(p, node->ast.st_while.condition);
            check_ast_node(p, node->ast.st_while.body);
            break;
            
        case AST_ST_RETURN:
            if (node->ast.st_return.ex) {
                check_ast_node(p, node->ast.st_return.ex);
            }
            break;
            
        case AST_EX_FUNC_CALL: {
            int argCount = 0;
            AstList *arg = node->ast.ex_func_call.args;
            while (arg != NULL) {
                argCount++;
                SemanticError argResult = check_ast_node(p, arg->node);
                if (argResult != SEM_CHECK_OK) return argResult;
                arg = arg->next;
            }
            
            SemanticError result = check_parameter_count(p, node->ast.ex_func_call.name, argCount);
            if (result != SEM_CHECK_OK) {
                return result;
            }
            break;
        }
            
        default:
            break;
    }
    
    return SEM_CHECK_OK;
}

SemanticError check_all_function_calls(Parser *p) {
    if (p->root == NULL) {
        return SEM_CHECK_OK;
    }
    
    SemanticError result = check_ast_node(p, p->root);
    
    if (result == SEM_CHECK_OK) {
        //printf("SEMANTIC: All semantic checks passed successfully\n");
    }
    
    return result;
}

void semantic_print_error(SemanticError error, const char *details) {
    switch (error) {
        case SEM_UNDEFINED_SYMBOL:
            fprintf(stderr, "Semantic Error: Undefined symbol '%s'\n", details);
            break;
        case SEM_PARAM_COUNT_MISMATCH:
            fprintf(stderr, "Semantic Error: Parameter count mismatch for '%s'\n", details);
            break;
        case SEM_TYPE_MISMATCH:
            fprintf(stderr, "Semantic Error: Type mismatch in %s\n", details);
            break;
        case SEM_INVALID_OPERATION:
            fprintf(stderr, "Semantic Error: Invalid operation in %s\n", details);
            break;
        case SEM_CHECK_OK:
            break;
        default:
            fprintf(stderr, "Semantic Error: Unknown error\n");
    }
}
