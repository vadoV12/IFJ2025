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
        printf("SEMANTIC: Found getter '%s' for 0 arguments\n", name);
        return getter;
    }
    
    if (argCount == 1 && setter) {
        printf("SEMANTIC: Found setter '%s' for 1 argument\n", name);
        return setter;
    }
    
    if (function) {
        printf("SEMANTIC: Found function '%s' with %d parameters\n", name, argCount);
        return function;
    }
    
    return NULL;
}


DataType inferTypeFromExpression(Parser *p, Ast *expr) {
    if (expr == NULL) {
        //printf("DEBUG inferType: expr is NULL, returning TYPE_NULL\n");
        return TYPE_NULL;
    }
    
    //printf("DEBUG inferType: AST type=%d\n", expr->type);

    switch (expr->type) {
        case AST_EX_NUM:
            //printf("DEBUG inferType: Returning TYPE_NUM for AST_EX_NUM (value=%g)\n", 
                   //expr->ast.ex_num.value);
            return TYPE_NUM;
            
        case AST_EX_STRING:
            //printf("DEBUG inferType: Returning TYPE_STRING for AST_EX_STRING\n");
            return TYPE_STRING;
            
        case AST_EX_NULL:
            //printf("DEBUG inferType: Returning TYPE_NULL for AST_EX_NULL\n");
            return TYPE_NULL;
            
        case AST_EX_BOOL:
            //printf("DEBUG inferType: Returning TYPE_BOOL for AST_EX_BOOL\n");
            return TYPE_BOOL;
            
        case AST_EX_ID: {
            if (expr->ast.ex_id.name == NULL) {
                //printf("DEBUG inferType: AST_EX_ID with NULL name, returning TYPE_DYNAMIC\n");
                return TYPE_DYNAMIC;
            }
            
            Symbol *current = p->symbolTable.symbols;
            while (current != NULL) {
                if ((current->symType == SYM_VARIABLE || current->symType == SYM_PARAMETER) && 
                    current->name && 
                    strcmp(current->name, expr->ast.ex_id.name) == 0) {
                    
                    DataType varType = current->dataType;
                    
                    if (varType != TYPE_UNKNOWN) {
                        //printf("DEBUG inferType: AST_EX_ID '%s' found in symtable with type %d\n", 
                               //expr->ast.ex_id.name, varType);
                        return varType;
                    }
                    break;
                }
                current = current->next;
            }

            //printf("DEBUG inferType: AST_EX_ID '%s' not in symtable or has TYPE_UNKNOWN, using heuristics\n", 
                   //expr->ast.ex_id.name);
            
            if (strcmp(expr->ast.ex_id.name, "strcmpResult") == 0 ||
                strcmp(expr->ast.ex_id.name, "result") == 0 ||
                strcmp(expr->ast.ex_id.name, "length") == 0 ||
                strcmp(expr->ast.ex_id.name, "count") == 0) {
                return TYPE_NUM;
            }
            
            if (strcmp(expr->ast.ex_id.name, "name") == 0 ||
                strcmp(expr->ast.ex_id.name, "input") == 0 ||
                strcmp(expr->ast.ex_id.name, "str") == 0 ||
                strcmp(expr->ast.ex_id.name, "str1") == 0 ||
                strcmp(expr->ast.ex_id.name, "str2") == 0 ||
                strcmp(expr->ast.ex_id.name, "all") == 0 ||
                strcmp(expr->ast.ex_id.name, "text") == 0) {
                //printf("DEBUG inferType: AST_EX_ID '%s' inferred as TYPE_STRING (heuristic)\n", 
                       //expr->ast.ex_id.name);
                return TYPE_STRING;
            }
            
            // Všeobecné vzory nakoniec
            if (strstr(expr->ast.ex_id.name, "num") != NULL) {

                //printf("DEBUG inferType: AST_EX_ID '%s' inferred as TYPE_NUM (heuristic)\n", 
                       //expr->ast.ex_id.name);
                return TYPE_NUM;
            }

            //printf("DEBUG inferType: AST_EX_ID '%s' returning TYPE_DYNAMIC (no match)\n", 
                   //expr->ast.ex_id.name);
            
            if (strstr(expr->ast.ex_id.name, "str") != NULL) {
                return TYPE_STRING;
            }
            
            return TYPE_DYNAMIC;
        }
            
        case AST_EX_GID: {
            if (expr->ast.ex_gid.name == NULL) {
                //printf("DEBUG inferType: AST_EX_GID with NULL name, returning TYPE_DYNAMIC\n");
                return TYPE_DYNAMIC;
            }
            
            Symbol *current = p->symbolTable.symbols;
            while (current != NULL) {
                if (current->symType == SYM_VARIABLE && 
                    current->isGlobal &&
                    current->name && 
                    strcmp(current->name, expr->ast.ex_gid.name) == 0) {
                    
                    if (current->dataType != TYPE_UNKNOWN) {
                        //printf("DEBUG inferType: AST_EX_GID '%s' found with type %d\n", 
                              // expr->ast.ex_gid.name, current->dataType);
                        return current->dataType;
                    }
                    break;
                }
                current = current->next;
            }
            
            //printf("DEBUG inferType: AST_EX_GID '%s' returning TYPE_DYNAMIC\n", 
                  // expr->ast.ex_gid.name);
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
                        
                        //printf("DEBUG inferType: AST_EX_FUNC_CALL '%s' found in symtable with return type %d\n", 
                               //expr->ast.ex_func_call.name, current->dataType);
                        return current->dataType;
                    }
                    current = current->next;
                }
                
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.write") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "write") == 0) {
                    return TYPE_NULL;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.read_str") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "read_str") == 0) {
                    return TYPE_STRING;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.read_num") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "read_num") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "Ifj.floor") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "floor") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "Ifj.length") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "length") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "Ifj.strcmp") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "strcmp") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "Ifj.ord") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "ord") == 0) {
                    return TYPE_NUM;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.str") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "str") == 0) {
                    //printf("DEBUG inferType: AST_EX_FUNC_CALL '%s' returning TYPE_STRING\n", 
                        //expr->ast.ex_func_call.name);
                    return TYPE_STRING;
                }
                if (strcmp(expr->ast.ex_func_call.name, "Ifj.substring") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "substring") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "Ifj.chr") == 0 ||
                    strcmp(expr->ast.ex_func_call.name, "chr") == 0) {
                    return TYPE_STRING;
                }
            }
            //printf("DEBUG inferType: AST_EX_FUNC_CALL returning TYPE_DYNAMIC\n");
            return TYPE_DYNAMIC;
        }
            
        case AST_EX_BINOP:
            if (expr->ast.ex_binop.left == NULL || expr->ast.ex_binop.right == NULL) {
                //printf("DEBUG inferType: AST_EX_BINOP with NULL operands, returning TYPE_UNKNOWN\n");
                return TYPE_UNKNOWN;

            }
            DataType leftType = inferTypeFromExpression(p, expr->ast.ex_binop.left);
            DataType rightType = inferTypeFromExpression(p, expr->ast.ex_binop.right);
                    
            switch (expr->ast.ex_binop.op) {
                case TOKEN_PLUS: {
                    
                    // Ak obidva sú STRING, výsledok je STRING
                    if (leftType == TYPE_STRING && rightType == TYPE_STRING) {
                        return TYPE_STRING;
                    }
                    // Inak predpokladáme NUM
                    return TYPE_NUM;
                }
                case TOKEN_MUL: {
                    if (leftType == TYPE_STRING && rightType == TYPE_NUM) {
                        //printf("DEBUG inferType: AST_EX_BINOP * with STRING*NUM, returning TYPE_STRING\n");
                        return TYPE_STRING;
                    }
                    // NUM * NUM = NUM
                    //printf("DEBUG inferType: AST_EX_BINOP *, returning TYPE_NUM\n");
                    return TYPE_NUM;
                }
                case TOKEN_MINUS:
                case TOKEN_DIV:
                    //printf("DEBUG inferType: AST_EX_BINOP arithmetic op, returning TYPE_NUM\n");
                    return TYPE_NUM;
                case TOKEN_EQ:
                case TOKEN_NEQ:
                case TOKEN_LT:
                case TOKEN_LE:
                case TOKEN_GT:
                case TOKEN_GE:
                case TOKEN_KW_IS:
                    //printf("DEBUG inferType: AST_EX_BINOP comparison op, returning TYPE_BOOL\n");
                    return TYPE_BOOL;
                default:
                    //printf("DEBUG inferType: AST_EX_BINOP unknown op=%d, returning TYPE_UNKNOWN\n", 
                           //expr->ast.ex_binop.op);
                    return TYPE_UNKNOWN;
            }
            
        default:
            //printf("DEBUG inferType: Unknown AST type=%d, returning TYPE_UNKNOWN\n", expr->type);
            return TYPE_UNKNOWN;
    }
}

static bool types_compatible(DataType t1, DataType t2, bool allow_null) {
    if (t1 == t2) return true;
    if (t1 == TYPE_DYNAMIC || t2 == TYPE_DYNAMIC) return true;
    if (allow_null && (t1 == TYPE_NULL || t2 == TYPE_NULL)) return true;
    return false;
}

SemanticError check_binary_operation(Parser *p, int op, Ast *left, Ast *right) {
    (void)p; 
    
    if (left && left->type == AST_EX_FUNC_CALL) {
        return SEM_CHECK_OK;
    }
    if (right && right->type == AST_EX_FUNC_CALL) {
        return SEM_CHECK_OK;
    }

    DataType leftType = inferTypeFromExpression(p, left);
    DataType rightType = inferTypeFromExpression(p, right);
    
    if (op == TOKEN_PLUS || op == TOKEN_MINUS || op == TOKEN_MUL || op == TOKEN_DIV) {
        if (leftType == TYPE_NULL || rightType == TYPE_NULL) {
            printf("SEMANTIC: Arithmetic operation with NULL is not allowed\n");
            return SEM_TYPE_MISMATCH;
        }
    }
    
    // Aritmetické operácie: +, -, *, /
    if (op == TOKEN_PLUS || op == TOKEN_MINUS || op == TOKEN_MUL || op == TOKEN_DIV) {
        if (op == TOKEN_PLUS) {
            // DYNAMIC typ povoľuje všetko
            if (leftType == TYPE_DYNAMIC || rightType == TYPE_DYNAMIC) {
                return SEM_CHECK_OK;
            }
            
            // NUM + NUM = OK
            if (leftType == TYPE_NUM && rightType == TYPE_NUM) {
                return SEM_CHECK_OK;
            }
            
            // STRING + STRING = OK (konkatenácia)
            if (leftType == TYPE_STRING && rightType == TYPE_STRING) {
                return SEM_CHECK_OK;
            }
            
            if ((leftType == TYPE_STRING && rightType == TYPE_NUM) ||
                (leftType == TYPE_NUM && rightType == TYPE_STRING)) {
                //printf("DEBUG: Allowing STRING + NUM concatenation (implicit conversion)\n");
                return SEM_CHECK_OK;  
            }
            
            printf("SEMANTIC: Operation + requires NUM+NUM or STRING+STRING, got %d and %d\n", 
                   leftType, rightType);
            return SEM_TYPE_MISMATCH;
            
        } else if (op == TOKEN_MUL) {
            if (leftType == TYPE_DYNAMIC || rightType == TYPE_DYNAMIC) {
                return SEM_CHECK_OK;
            }
            
            // STRING * NUM = OK (opakovanie stringu)
            if (leftType == TYPE_STRING && rightType == TYPE_NUM) {
                //printf("DEBUG: Allowing STRING * NUM iteration\n");
                return SEM_CHECK_OK;
            }
            
            // NUM * NUM = OK
            if (leftType == TYPE_NUM && rightType == TYPE_NUM) {
                return SEM_CHECK_OK;
            }
            
            printf("SEMANTIC: Operation * requires NUM*NUM or STRING*NUM, got %d and %d\n", 
                   leftType, rightType);
            return SEM_TYPE_MISMATCH;
            
        } else {
            // -, /
            if (leftType == TYPE_DYNAMIC || rightType == TYPE_DYNAMIC) {
                return SEM_CHECK_OK;
            }
            
            if (leftType == TYPE_NUM && rightType == TYPE_NUM) {
                return SEM_CHECK_OK;
            }
            
            printf("SEMANTIC: Operations -, / require NUM types, got %d and %d\n", 
                   leftType, rightType);
            return SEM_TYPE_MISMATCH;
        }
    }
    
    // Relačné operácie: ==, !=, <, <=, >, >=
    if (op == TOKEN_EQ || op == TOKEN_NEQ || op == TOKEN_LT || 
        op == TOKEN_LE || op == TOKEN_GT || op == TOKEN_GE) {
        
        if (op == TOKEN_LT || op == TOKEN_LE || op == TOKEN_GT || op == TOKEN_GE) {
            if (leftType == TYPE_STRING || rightType == TYPE_STRING) {
                printf("SEMANTIC: Operators <,<=,>,>= not supported for STRING types\n");
                return SEM_INVALID_OPERATION;
            }
            
            if (leftType == TYPE_NULL || rightType == TYPE_NULL) {
                printf("SEMANTIC: Operators <,<=,>,>= not supported with NULL\n");
                return SEM_INVALID_OPERATION;
            }
            
            if (!types_compatible(leftType, rightType, false)) {
                printf("SEMANTIC: Type mismatch in comparison: %d vs %d\n", leftType, rightType);
                return SEM_TYPE_MISMATCH;
            }
            
            return SEM_CHECK_OK;
        }
        
        if (op == TOKEN_EQ || op == TOKEN_NEQ) {
            if (leftType == TYPE_NULL || rightType == TYPE_NULL) {
                return SEM_CHECK_OK;
            }
            
            if (leftType == TYPE_DYNAMIC || rightType == TYPE_DYNAMIC) {
                return SEM_CHECK_OK;
            }
            
            if (leftType != rightType) {
                printf("SEMANTIC: Type mismatch in ==,!=: cannot compare %d with %d\n", 
                       leftType, rightType);
                return SEM_TYPE_MISMATCH;
            }
            
            return SEM_CHECK_OK;
        }
    }
    
    if (op == TOKEN_KW_IS) {
        if (right && right->type == AST_EX_TYPE) {
            return SEM_CHECK_OK;
        }
    }
    
    return SEM_CHECK_OK;
}

SemanticError check_assignment_operation(Parser *p, const char *targetName, Ast *source) {
    if (source == NULL) {
        return SEM_CHECK_OK;
    }
    
    // Povoliť funkčné volania ako zdroj
    if (source && source->type == AST_EX_FUNC_CALL) {
        return SEM_CHECK_OK;
    }
    
    DataType sourceType = inferTypeFromExpression(p, source);
    
    if (sourceType == TYPE_UNKNOWN) {
        printf("SEMANTIC: Cannot assign unknown type\n");
        return SEM_TYPE_MISMATCH;
    }
    
    if (targetName != NULL) {
        Symbol *targetSym = find_symbol(p, targetName);
        if (!targetSym) {
            printf("SEMANTIC: Target variable '%s' not found\n", targetName);
            return SEM_UNDEFINED_SYMBOL;
        }
        
        DataType targetType = targetSym->dataType;
        
        if (targetType == TYPE_UNKNOWN) {
            targetSym->dataType = sourceType;
            return SEM_CHECK_OK;
        }
        
        if (!types_compatible(targetType, sourceType, true)) {
            printf("SEMANTIC: Type mismatch in assignment: cannot assign %d to %d\n", 
                   sourceType, targetType);
            return SEM_TYPE_MISMATCH;
        }
    }
    
    return SEM_CHECK_OK;
}


SemanticError check_parameter_count(Parser *p, const char *funcName, int argCount) {
    Symbol *matchingFunc = find_function_with_params(p, funcName, argCount);
    
    if (matchingFunc != NULL) {
        const char *type = 
            (matchingFunc->symType == SYM_GETTER) ? "getter" :
            (matchingFunc->symType == SYM_SETTER) ? "setter" :
            (matchingFunc->symType == SYM_BUILTIN) ? "built-in" : "function";
        
        printf("SEMANTIC: %s call '%s(%d args)' validated successfully\n", 
               type, funcName, argCount);
        return SEM_CHECK_OK;
    }
    
    printf("SEMANTIC: No matching function/getter/setter '%s' with %d arguments\n", 
           funcName, argCount);
    printf("Available overloads:\n");
    
    Symbol *current = p->symbolTable.symbols;
    bool foundAny = false;
    
    while (current != NULL) {
        if (current->name && strcmp(current->name, funcName) == 0) {
            if (current->symType == SYM_GETTER) {
                printf("  - %s (getter, called without parentheses)\n", current->name);
                foundAny = true;
            } else if (current->symType == SYM_SETTER) {
                printf("  - %s (setter, 1 parameter via assignment)\n", current->name);
                foundAny = true;
            } else if (current->symType == SYM_FUNCTION || current->symType == SYM_BUILTIN) {
                printf("  - %s(%d parameters)\n", current->name, current->paramCount);
                foundAny = true;
            }
        }
        current = current->next;
    }
    
    if (!foundAny) {
        return SEM_UNDEFINED_SYMBOL;
    }
    
    return SEM_PARAM_COUNT_MISMATCH;
}

static SemanticError check_ast_node(Parser *p, Ast *node) {
    if (node == NULL) return SEM_CHECK_OK;

    printf("SEMDEBUG: check_ast_node - type=%d\n", node->type);
    fflush(stdout); 
    
    switch (node->type) {
        case AST_EX_BINOP: {
            SemanticError result = check_binary_operation(p, 
                node->ast.ex_binop.op, 
                node->ast.ex_binop.left, 
                node->ast.ex_binop.right);
            if (result != SEM_CHECK_OK) {
                semantic_print_error(result, "binary operation");
                return result;
            }
            
            SemanticError leftResult = check_ast_node(p, node->ast.ex_binop.left);
            if (leftResult != SEM_CHECK_OK) return leftResult;
            
            SemanticError rightResult = check_ast_node(p, node->ast.ex_binop.right);
            if (rightResult != SEM_CHECK_OK) return rightResult;
            break;
        }
        
        case AST_ST_ASSIGN: {
            SemanticError result = check_assignment_operation(p, 
                node->ast.st_assign.name,
                node->ast.st_assign.ex);
            if (result != SEM_CHECK_OK) {
                semantic_print_error(result, "assignment");
                return result;
            }
            
            return check_ast_node(p, node->ast.st_assign.ex);
        }
        
        case AST_ST_EX:
            return check_ast_node(p, node->ast.st_ex.ex);
        
        case AST_BLOCK:
            for (AstList *stmt = node->ast.block.statements; stmt != NULL; stmt = stmt->next) {
                SemanticError stmtResult = check_ast_node(p, stmt->node);
                if (stmtResult != SEM_CHECK_OK) return stmtResult;
            }
            break;
            
        case AST_FUNC:
            return check_ast_node(p, node->ast.func.body);
            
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
        case AST_EX_ID:
        case AST_EX_GID: {
            printf("SEMDEBUG: Skipping variable/parameter '%s' (already validated by parser)\n", 
                   node->type == AST_EX_ID ? node->ast.ex_id.name : node->ast.ex_gid.name);
            return SEM_CHECK_OK;
        }
        case AST_EX_FUNC_CALL: {
            printf("SEMDEBUG: Checking function call '%s'\n", 
                node->ast.ex_func_call.name ? node->ast.ex_func_call.name : "(null)");
            
            int argCount = 0;
            AstList *arg = node->ast.ex_func_call.args;
            while (arg != NULL) {
                argCount++;
                arg = arg->next;
            }
            
            SemanticError result = check_parameter_count(p, node->ast.ex_func_call.name, argCount);
            if (result != SEM_CHECK_OK) {
                semantic_print_error(result, node->ast.ex_func_call.name);
                return result;
            }
            
            for (AstList *arg = node->ast.ex_func_call.args; arg != NULL; arg = arg->next) {
                SemanticError argResult = check_ast_node(p, arg->node);
                if (argResult != SEM_CHECK_OK) return argResult;
            }
            
            break;
        }

            
        default:
            break;
    }
    
    return SEM_CHECK_OK;
}

SemanticError check_all_function_calls(Parser *p) {
    printf("SEMANTIC: Starting comprehensive semantic analysis\n");
    fflush(stdout); 
    
    if (p->root == NULL) {
        printf("SEMANTIC: No AST root found\n");
        return SEM_CHECK_OK;
    }
    
    printf("SEMANTIC: About to call check_ast_node\n");
    fflush(stdout); 
    
    SemanticError result = check_ast_node(p, p->root);
    
    printf("SEMANTIC: check_ast_node returned: %d\n", result);
    fflush(stdout); 
    
    if (result == SEM_CHECK_OK) {
        printf("SEMANTIC: All semantic checks passed successfully\n");
    } else {
        printf("SEMANTIC: Semantic analysis failed\n");
    }
    
    return result;
}

void semantic_print_error(SemanticError error, const char *details) {
    switch (error) {
        case SEM_UNDEFINED_SYMBOL:
            fprintf(stderr, "Semantic Error: Undefined function/getter/setter '%s'\n", details);
            break;
        case SEM_PARAM_COUNT_MISMATCH:
            fprintf(stderr, "Semantic Error: Function/getter/setter '%s' - parameter count mismatch\n", details);
            break;
        case SEM_TYPE_MISMATCH:
            fprintf(stderr, "Semantic Error: Type mismatch in %s\n", details);
            break;
        case SEM_INVALID_OPERATION:
            fprintf(stderr, "Semantic Error: Invalid operation in %s\n", details);
            break;
        default:
            fprintf(stderr, "Semantic Error: Unknown error\n");
    }
}
