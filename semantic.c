// - - - ---------------- semantic.c -------------------- - - -
// Projekt: Implementacia kompilatora pre jazyk IFJ25
// Autor: Filip Krajcovic (xkrajcf00)

/**
 *  Implementacia semantickej analyzy pre IFJ25
 *
 * Tento modul vykonava semanticke kontroly AST stromu, ktory bol vytvoreny
 * parserom.
 * - Kontrola typovej kompatibility pri operaciach a priradeniach
 * - Overenie existencie a spravneho pouzivania premennych a funkcii
 * - Kontrolu poctu a typov parametrov pri volaniach funkcii
 * - Overenie vstavaných funkcii (built-in functions)
 */
#include "semantic.h"

/**
 * @brief Hlada symbol v tabulke symbolov podla mena
 *
 * Prehladava linearny zoznam symbolov a vracia prvy symbol s danym menom.
 *
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param name Nazov hladaneho symbolu
 * @return Symbol* Ukazatel na najdeny symbol, NULL ak neexistuje
 */
static Symbol *find_symbol(Parser *p, const char *name) {
    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->name && strcmp(current->name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/**
 * @brief Hlada funkciu s presnym poctom parametrov
 *
 * Hlada funkciu, getter alebo setter v tabulke symbolov, ktory ma presne
 * zadany pocet parametrov. Rozlisuje medzi:
 * - Getter (0 parametrov)
 * - Setter (1 parameter)
 * - Bezna funkcia (presny pocet parametrov)
 *
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param name Nazov hladanej funkcie
 * @param argCount Pozadovany pocet argumentov
 * @return Symbol* Ukazatel na zodpovedajuci symbol, NULL ak nebola najdena zhoda
 */
static Symbol *find_function_with_params(Parser *p, const char *name, int argCount) {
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

    if (argCount == 0 && getter) return getter;
    if (argCount == 1 && setter) return setter;
    if (function) return function;

    return NULL;
}

DataType infer_type_from_expression(Parser *p, Ast *expr) {
    if (expr == NULL) return TYPE_NULL;

    switch (expr->type) {
        case AST_EX_NUM:
        case AST_EX_FLOAT:
            return TYPE_NUM;
        case AST_EX_STRING:
            return TYPE_STRING;
        case AST_EX_NULL:
            return TYPE_NULL;
        case AST_EX_BOOL:
            return TYPE_BOOL;

        case AST_EX_ID: {
            if (expr->ast.ex_id.name == NULL) return TYPE_DYNAMIC;

            Symbol *current = p->symbolTable.symbols;
            while (current != NULL) {
                if ((current->symType == SYM_VARIABLE || current->symType == SYM_PARAMETER) && current->name &&
                    strcmp(current->name, expr->ast.ex_id.name) == 0) {
                    DataType varType = current->dataType;
                    if (varType != TYPE_UNKNOWN) {
                        return varType;
                    }
                    return TYPE_DYNAMIC;
                }
                current = current->next;
            }
            return TYPE_DYNAMIC;
        }

        case AST_EX_GID: {
            if (expr->ast.ex_gid.name == NULL) return TYPE_DYNAMIC;

            Symbol *current = p->symbolTable.symbols;
            while (current != NULL) {
                if (current->symType == SYM_VARIABLE && current->isGlobal && current->name &&
                    strcmp(current->name, expr->ast.ex_gid.name) == 0) {
                    if (current->dataType != TYPE_UNKNOWN) {
                        return current->dataType;
                    }
                    break;
                }
                current = current->next;
            }
            return TYPE_DYNAMIC;
        }

        case AST_EX_FUNC_CALL: {
            if (expr->ast.ex_func_call.name) {
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if ((current->symType == SYM_FUNCTION || current->symType == SYM_BUILTIN ||
                         current->symType == SYM_GETTER) &&
                        current->name && strcmp(current->name, expr->ast.ex_func_call.name) == 0) {
                        return current->dataType;
                    }
                    current = current->next;
                }

                const char *n = expr->ast.ex_func_call.name;
                if (strcmp(n, "Ifj.write") == 0 || strcmp(n, "write") == 0) return TYPE_NULL;
                if (strcmp(n, "Ifj.read_str") == 0 || strcmp(n, "read_str") == 0) return TYPE_STRING;
                if (strcmp(n, "Ifj.read_num") == 0 || strcmp(n, "read_num") == 0) return TYPE_NUM;
                if (strcmp(n, "Ifj.floor") == 0 || strcmp(n, "floor") == 0) return TYPE_NUM;
                if (strcmp(n, "Ifj.length") == 0 || strcmp(n, "length") == 0) return TYPE_NUM;
                if (strcmp(n, "Ifj.strcmp") == 0 || strcmp(n, "strcmp") == 0) return TYPE_NUM;
                if (strcmp(n, "Ifj.ord") == 0 || strcmp(n, "ord") == 0) return TYPE_NUM;
                if (strcmp(n, "Ifj.str") == 0 || strcmp(n, "str") == 0) return TYPE_STRING;
                if (strcmp(n, "Ifj.substring") == 0 || strcmp(n, "substring") == 0) return TYPE_STRING;
                if (strcmp(n, "Ifj.chr") == 0 || strcmp(n, "chr") == 0) return TYPE_STRING;
            }
            return TYPE_DYNAMIC;
        }

        case AST_EX_BINOP:
            if (expr->ast.ex_binop.left == NULL || expr->ast.ex_binop.right == NULL) {
                return TYPE_UNKNOWN;
            }

            DataType leftType = infer_type_from_expression(p, expr->ast.ex_binop.left);
            DataType rightType = infer_type_from_expression(p, expr->ast.ex_binop.right);

            switch (expr->ast.ex_binop.op) {
                case TOKEN_PLUS: {
                    if (leftType == TYPE_STRING && rightType == TYPE_STRING) return TYPE_STRING;
                    if (leftType == TYPE_NUM && rightType == TYPE_NUM) return TYPE_NUM;
                    return TYPE_DYNAMIC;
                }
                case TOKEN_MUL: {
                    if (leftType == TYPE_STRING && rightType == TYPE_NUM) return TYPE_STRING;
                    if (leftType == TYPE_NUM && rightType == TYPE_NUM) return TYPE_NUM;
                    return TYPE_DYNAMIC;
                }
                case TOKEN_MINUS:
                case TOKEN_DIV:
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

        case AST_EX_TYPE:
            return TYPE_BOOL;

        default:
            return TYPE_UNKNOWN;
    }
}

/**
 * @brief Kontroluje ci je typ numerickeho charakteru
 *
 * @param type Typ na kontrolu
 * @return true ak je typ NUM, DYNAMIC alebo UNKNOWN
 */
static bool is_numeric_type(DataType type) {
    return type == TYPE_NUM || type == TYPE_DYNAMIC || type == TYPE_UNKNOWN;
}

/**
 * @brief Kontroluje ci je typ stringoveho charakteru
 *
 * @param type Typ na kontrolu
 * @return true ak je typ STRING, DYNAMIC alebo UNKNOWN
 */
static bool is_string_type(DataType type) {
    return type == TYPE_STRING || type == TYPE_DYNAMIC || type == TYPE_UNKNOWN;
}

/**
 * @brief Kontroluje ci je AST uzol celociselny literal
 *
 * @param node AST uzol na kontrolu
 * @return true ak je uzol celociselny literal (bez desatinnej casti)
 */
static bool is_integer_literal(Ast *node) {
    if (node == NULL) return false;

    if (node->type == AST_EX_NUM) {
        double value = node->ast.ex_num.value;
        return value == (double)((long long)value);
    }

    return false;
}

/**
 * @brief Kontroluje volanie vstavanej funkcie (built-in)
 *
 * Overuje pocet a typy argumentov pre vstavane funkcie ako read_str,
 * read_num, write, floor, length, substring, strcmp, ord, chr, str.
 *
 * @param p Ukazatel na parser s tabulkou symbolov
 * @param funcName Nazov vstavanej funkcie
 * @param args Zoznam argumentov pri volani
 * @return error_code NO_ERROR ak je volanie spravne, prislusny error kod inak
 */
static error_code check_builtin_function(Parser *p, const char *funcName, AstList *args) {
    int argCount = 0;
    AstList *arg = args;
    while (arg != NULL) {
        argCount++;
        arg = arg->next;
    }

    const char *baseName = funcName;
    if (strncmp(funcName, "Ifj.", 4) == 0) {
        baseName = funcName + 4;
    }

    // read_str() - bez parametrov, vracia string
    if (strcmp(baseName, "read_str") == 0) {
        if (argCount != 0) {
            return STATIC_SEM_PARAM_ERROR;
        }
        return NO_ERROR;
    }

    // read_num() - bez parametrov, vracia cislo
    if (strcmp(baseName, "read_num") == 0) {
        if (argCount != 0) {
            return STATIC_SEM_PARAM_ERROR;
        }
        return NO_ERROR;
    }

    // write(x) - jeden parameter lubovolneho typu
    if (strcmp(baseName, "write") == 0) {
        if (argCount != 1) {
            return STATIC_SEM_PARAM_ERROR;
        }
        return NO_ERROR;
    }

    // floor(x) - jeden numerickey parameter
    if (strcmp(baseName, "floor") == 0) {
        if (argCount != 1) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param = args->node;
        DataType paramType = infer_type_from_expression(p, param);

        if (paramType == TYPE_NUM || paramType == TYPE_DYNAMIC || paramType == TYPE_UNKNOWN) {
            return NO_ERROR;
        }

        return STATIC_SEM_PARAM_ERROR;
    }

    // str(x) - konverzia lubovolneho typu na string
    if (strcmp(baseName, "str") == 0) {
        if (argCount != 1) {
            return STATIC_SEM_PARAM_ERROR;
        }
        return NO_ERROR;
    }

    // length(s) - jeden stringovy parameter
    if (strcmp(baseName, "length") == 0) {
        if (argCount != 1) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param = args->node;
        DataType paramType = infer_type_from_expression(p, param);

        if (paramType == TYPE_STRING || paramType == TYPE_DYNAMIC || paramType == TYPE_UNKNOWN) {
            return NO_ERROR;
        }

        return STATIC_SEM_PARAM_ERROR;
    }

    // substring(s, i, j) - string a dve celociselne hodnoty
    if (strcmp(baseName, "substring") == 0) {
        if (argCount != 3) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param1 = args->node;
        Ast *param2 = args->next->node;
        Ast *param3 = args->next->next->node;

        DataType type1 = infer_type_from_expression(p, param1);
        DataType type2 = infer_type_from_expression(p, param2);
        DataType type3 = infer_type_from_expression(p, param3);

        if (type1 != TYPE_STRING && type1 != TYPE_DYNAMIC && type1 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (type2 != TYPE_NUM && type2 != TYPE_DYNAMIC && type2 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (type3 != TYPE_NUM && type3 != TYPE_DYNAMIC && type3 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (is_integer_literal(param2) == false && param2->type == AST_EX_NUM) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (is_integer_literal(param3) == false && param3->type == AST_EX_NUM) {
            return STATIC_SEM_PARAM_ERROR;
        }

        return NO_ERROR;
    }

    // strcmp(s1, s2) - dva stringove parametre
    if (strcmp(baseName, "strcmp") == 0) {
        if (argCount != 2) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param1 = args->node;
        Ast *param2 = args->next->node;

        DataType type1 = infer_type_from_expression(p, param1);
        DataType type2 = infer_type_from_expression(p, param2);

        if (type1 != TYPE_STRING && type1 != TYPE_DYNAMIC && type1 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (type2 != TYPE_STRING && type2 != TYPE_DYNAMIC && type2 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        return NO_ERROR;
    }

    // ord(s, i) - string a celociselny index
    if (strcmp(baseName, "ord") == 0) {
        if (argCount != 2) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param1 = args->node;
        Ast *param2 = args->next->node;

        DataType type1 = infer_type_from_expression(p, param1);
        DataType type2 = infer_type_from_expression(p, param2);

        if (type1 != TYPE_STRING && type1 != TYPE_DYNAMIC && type1 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (type2 != TYPE_NUM && type2 != TYPE_DYNAMIC && type2 != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (is_integer_literal(param2) == false && param2->type == AST_EX_NUM) {
            return STATIC_SEM_PARAM_ERROR;
        }

        return NO_ERROR;
    }

    // chr(i) - celociselny ASCII kod
    if (strcmp(baseName, "chr") == 0) {
        if (argCount != 1) {
            return STATIC_SEM_PARAM_ERROR;
        }

        Ast *param = args->node;
        DataType paramType = infer_type_from_expression(p, param);

        if (paramType != TYPE_NUM && paramType != TYPE_DYNAMIC && paramType != TYPE_UNKNOWN) {
            return STATIC_SEM_PARAM_ERROR;
        }

        if (is_integer_literal(param) == false && param->type == AST_EX_NUM) {
            return STATIC_SEM_PARAM_ERROR;
        }

        return NO_ERROR;
    }

    return NO_ERROR;
}

error_code check_binary_operation(Parser *p, int op, Ast *left, Ast *right) {
    DataType leftType = infer_type_from_expression(p, left);
    DataType rightType = infer_type_from_expression(p, right);

    if (left && left->type == AST_EX_FUNC_CALL) {
        return NO_ERROR;
    }
    if (right && right->type == AST_EX_FUNC_CALL) {
        return NO_ERROR;
    }

    if (op == TOKEN_PLUS || op == TOKEN_MINUS || op == TOKEN_MUL || op == TOKEN_DIV) {
        if (op == TOKEN_PLUS) {
            // Scitanie: NUM + NUM alebo STRING + STRING
            bool leftIsNum = is_numeric_type(leftType);
            bool rightIsNum = is_numeric_type(rightType);
            bool leftIsStr = is_string_type(leftType);
            bool rightIsStr = is_string_type(rightType);

            if ((leftType == TYPE_DYNAMIC || leftType == TYPE_UNKNOWN) &&
                (rightType == TYPE_DYNAMIC || rightType == TYPE_UNKNOWN)) {
                return NO_ERROR;
            }

            if ((leftIsNum && rightIsNum) || (leftIsStr && rightIsStr)) {
                return NO_ERROR;
            }

            // Zakazane: NUM + STRING alebo STRING + NUM (ale nie ak je jedno
            // DYNAMIC/UNKNOWN)
            if ((leftIsNum && rightIsStr) || (leftIsStr && rightIsNum)) {
                // Ak je aspon jeden DYNAMIC/UNKNOWN, povolime
                if (leftType == TYPE_DYNAMIC || leftType == TYPE_UNKNOWN || rightType == TYPE_DYNAMIC ||
                    rightType == TYPE_UNKNOWN) {
                    return NO_ERROR;
                }
                return STATIC_SEM_COMPATIBILITY_ERROR;
            }

            // Ak je aspon jeden DYNAMIC/UNKNOWN, povolime
            if (leftType == TYPE_DYNAMIC || leftType == TYPE_UNKNOWN || rightType == TYPE_DYNAMIC ||
                rightType == TYPE_UNKNOWN) {
                return NO_ERROR;
            }

            return STATIC_SEM_COMPATIBILITY_ERROR;

        } else if (op == TOKEN_MUL) {  // Nasobenie: NUM * NUM alebo STRING * NUM
            // MUL: NUM * NUM alebo STRING * NUM (ale NUM musi byt integer pre STRING * NUM)
            if (is_numeric_type(leftType) && is_numeric_type(rightType)) {
                return NO_ERROR;
            }
            if (is_string_type(leftType) && is_numeric_type(rightType)) {
                // STRING * NUM: prava strana musi byť integer literal alebo
                // DYNAMIC/UNKNOWN
                if (rightType == TYPE_DYNAMIC || rightType == TYPE_UNKNOWN) {
                    return NO_ERROR;
                }
                // Musi byť integer literal
                if (is_integer_literal(right)) {
                    return NO_ERROR;
                }
                // Ak je to NUM ale nie integer literal, chyba
                return STATIC_SEM_COMPATIBILITY_ERROR;
            }
            return STATIC_SEM_COMPATIBILITY_ERROR;

        } else {
            // Odcitanie a delenie: NUM - NUM, NUM / NUM
            if (is_numeric_type(leftType) && is_numeric_type(rightType)) {
                return NO_ERROR;
            }
            return STATIC_SEM_COMPATIBILITY_ERROR;
        }
    }
    // Porovnavania
    if (op == TOKEN_EQ || op == TOKEN_NEQ || op == TOKEN_LT || op == TOKEN_LE || op == TOKEN_GT || op == TOKEN_GE) {
        // EQ a NEQ: povolene pre lubovolne typy (aj NULL)
        if (op == TOKEN_EQ || op == TOKEN_NEQ) {
            return NO_ERROR;
        }

        // LT, LE, GT, GE: kontrola typov
        if (op == TOKEN_LT || op == TOKEN_LE || op == TOKEN_GT || op == TOKEN_GE) {
            if (leftType == TYPE_NULL || rightType == TYPE_NULL) {
                return STATIC_SEM_COMPATIBILITY_ERROR;
            }

            if (leftType == TYPE_BOOL || rightType == TYPE_BOOL) {
                return STATIC_SEM_COMPATIBILITY_ERROR;
            }

            bool leftIsNum = is_numeric_type(leftType);
            bool rightIsNum = is_numeric_type(rightType);
            bool leftIsStr = is_string_type(leftType);
            bool rightIsStr = is_string_type(rightType);

            // Ak su oba DYNAMIC/UNKNOWN, povolime
            if ((leftType == TYPE_DYNAMIC || leftType == TYPE_UNKNOWN) &&
                (rightType == TYPE_DYNAMIC || rightType == TYPE_UNKNOWN)) {
                return NO_ERROR;
            }

            // Povolene: NUM op NUM alebo STRING op STRING
            if ((leftIsNum && rightIsNum) || (leftIsStr && rightIsStr)) {
                return NO_ERROR;
            }

            // Zakazane: miesanie NUM a STRING
            if ((leftIsNum && rightIsStr) || (leftIsStr && rightIsNum)) {
                return STATIC_SEM_COMPATIBILITY_ERROR;
            }

            // Vsetko ostatne je zakazane
            return STATIC_SEM_COMPATIBILITY_ERROR;
        }
    }

    if (op == TOKEN_KW_IS) {
        if (right && right->type == AST_EX_TYPE) {
            return NO_ERROR;
        }
        return STATIC_SEM_COMPATIBILITY_ERROR;
    }

    return NO_ERROR;
}

error_code check_assignment_operation(Parser *p, const char *targetName, Ast *source) {
    if (source == NULL) return NO_ERROR;
    if (source && source->type == AST_EX_FUNC_CALL) return NO_ERROR;

    DataType sourceType = infer_type_from_expression(p, source);

    if (sourceType == TYPE_UNKNOWN) {
    }

    if (targetName == NULL) return NO_ERROR;

    Symbol *targetSym = find_symbol(p, targetName);
    if (!targetSym) {
        // Specialne premenne zacinajuce "__" su ignorovane
        if (targetName && targetName[0] == '_' && targetName[1] == '_') return NO_ERROR;
        return SEM_UNDEFINED_ERROR;
    }
    // Aktualizacia typu premennej
    targetSym->dataType = sourceType;
    return NO_ERROR;
}

error_code check_parameter_count(Parser *p, const char *funcName, int argCount) {
    Symbol *matchingFunc = find_function_with_params(p, funcName, argCount);
    if (matchingFunc != NULL) return NO_ERROR;

    Symbol *current = p->symbolTable.symbols;
    bool foundAny = false;
    while (current != NULL) {
        if (current->name && strcmp(current->name, funcName) == 0) {
            foundAny = true;
            break;
        }
        current = current->next;
    }

    if (!foundAny) return SEM_UNDEFINED_ERROR;
    return STATIC_SEM_PARAM_ERROR;
}

/**
 * @brief Rekurzivne kontroluje semanticku spravnost AST uzla
 *
 * Hlavna rekurzivna funkcia pre prechod AST stromom. Pre kazdy typ uzla
 * vykonava prislusne semanticke kontroly.
 *
 * @param p Ukazatel na parser s tabulkou symbolov
 * @param node AST uzol na kontrolu
 * @return error_code NO_ERROR ak je vsetko v poriadku, prislusny error kod inak
 */
static error_code check_ast_node(Parser *p, Ast *node) {
    if (node == NULL) return NO_ERROR;

    switch (node->type) {
        case AST_EX_BINOP: {
            error_code result =
                check_binary_operation(p, node->ast.ex_binop.op, node->ast.ex_binop.left, node->ast.ex_binop.right);
            if (result != NO_ERROR) return result;

            error_code leftResult = check_ast_node(p, node->ast.ex_binop.left);
            if (leftResult != NO_ERROR) return leftResult;

            error_code rightResult = check_ast_node(p, node->ast.ex_binop.right);
            if (rightResult != NO_ERROR) return rightResult;
            break;
        }

        case AST_ST_ASSIGN: {
            error_code result = check_assignment_operation(p, node->ast.st_assign.name, node->ast.st_assign.ex);
            if (result != NO_ERROR) return result;
            return check_ast_node(p, node->ast.st_assign.ex);
        }

        case AST_ST_EX:
            return check_ast_node(p, node->ast.st_ex.ex);

        case AST_BLOCK:
            for (AstList *stmt = node->ast.block.statements; stmt != NULL; stmt = stmt->next) {
                error_code stmtResult = check_ast_node(p, stmt->node);
                if (stmtResult != NO_ERROR) return stmtResult;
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
                error_code funcResult = check_ast_node(p, func->node);
                if (funcResult != NO_ERROR) return funcResult;
            }
            break;

        case AST_ST_IF: {
            error_code condResult = check_ast_node(p, node->ast.st_if.condition);
            if (condResult != NO_ERROR) return condResult;

            error_code ifBlockResult = check_ast_node(p, node->ast.st_if.ifBlock);
            if (ifBlockResult != NO_ERROR) return ifBlockResult;

            if (node->ast.st_if.elseBlock) {
                error_code elseBlockResult = check_ast_node(p, node->ast.st_if.elseBlock);
                if (elseBlockResult != NO_ERROR) return elseBlockResult;
            }
            break;
        }

        case AST_ST_WHILE: {
            error_code condResult = check_ast_node(p, node->ast.st_while.condition);
            if (condResult != NO_ERROR) return condResult;

            error_code bodyResult = check_ast_node(p, node->ast.st_while.body);
            if (bodyResult != NO_ERROR) return bodyResult;
            break;
        }

        case AST_ST_RETURN: {
            if (node->ast.st_return.ex) {
                error_code exResult = check_ast_node(p, node->ast.st_return.ex);
                if (exResult != NO_ERROR) return exResult;
            }
            break;
        }

        case AST_EX_FUNC_CALL: {
            int argCount = 0;
            AstList *arg = node->ast.ex_func_call.args;

            while (arg != NULL) {
                argCount++;
                error_code argResult = check_ast_node(p, arg->node);
                if (argResult != NO_ERROR) return argResult;
                arg = arg->next;
            }

            error_code result = check_parameter_count(p, node->ast.ex_func_call.name, argCount);
            if (result != NO_ERROR) return result;

            Symbol *funcSym = find_symbol(p, node->ast.ex_func_call.name);
            if (funcSym && funcSym->symType == SYM_BUILTIN) {
                error_code builtinResult =
                    check_builtin_function(p, node->ast.ex_func_call.name, node->ast.ex_func_call.args);
                if (builtinResult != NO_ERROR) return builtinResult;
            }

            break;
        }
        default:
            break;
    }
    return NO_ERROR;
}

error_code check_all_function_calls(Parser *p) {
    if (p->root == NULL) return NO_ERROR;
    return check_ast_node(p, p->root);
}

void semantic_print_error(error_code error, const char *details) {
    switch (error) {
        case SEM_UNDEFINED_ERROR:
            fprintf(stderr, "Semantic Error: Undefined symbol '%s'\n", details);
            break;
        case STATIC_SEM_PARAM_ERROR:
            fprintf(stderr, "Semantic Error: Parameter count mismatch for '%s'\n", details);
            break;
        case STATIC_SEM_COMPATIBILITY_ERROR:
            fprintf(stderr, "Semantic Error: Type mismatch or invalid operation in %s\n", details);
            break;
        case NO_ERROR:
            break;
        default:
            fprintf(stderr, "Semantic Error: Unknown error code %d\n", error);
    }
}
