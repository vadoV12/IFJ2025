/**
* @file ast.c
* @brief Implementacia funkcii pre pracu s abstraktnym syntaktickym stromom (AST)
*
* @author Ondrej Rohar (xroharo00)
*/

#include "ast.h"
#include "scanner.h"
#include "error.h"
#include <stdlib.h>
#include <stdio.h>

/**
* @brief Alokacia pamate s kontrolou neuspesnej alokacie
* @param num Pocet prvkov
* @param size Velkost jedneho prvku
* @return Ukazovatel na alokovanu pamat
* @note Pri chybe alokacie pamati ukonci program s kodom INTERNAL_ERROR
*/
static void *xcalloc(size_t num, size_t size) {
    void *ptr = calloc(num, size);
    if (ptr == NULL) {
        fprintf(stderr, "Internal error: memory allocation failed\n");
        exit(INTERNAL_ERROR);
    }
    return ptr;
}

/**
* @brief Alokuje a inicializuje novy uzol AST daneho typu
* @param type Typ uzla
* @return Ukazovatel na novy uzol
*/
Ast *ast_new(AstType type) {
    Ast *node = (Ast *)xcalloc(1, sizeof(Ast));
    node->type = type;
    return node;
}

/**
* @brief Vytvori korenovy uzol programu (AST_PROGRAM)
* @return Ukazovatel na uzol programu
*/
Ast *ast_program(void) {
    Ast *node = ast_new(AST_PROGRAM);
    node->ast.program.functions = NULL;
    return node;
}

/**
* @brief Vytvori uzol funkcie (AST_FUNC)
* @param name Nazov funkcie
* @param isStatic Priznak statickej funkcie
* @param functionDepth Hlbka ramca funkcie
* @return Ukazovatel na uzol funkcie
*/
Ast *ast_func(char *name, bool isStatic, int functionDepth) {
    Ast *node = ast_new(AST_FUNC);
    node->ast.func.name = name;
    node->ast.func.isStatic = isStatic;
    node->ast.func.functionDepth = functionDepth;
    node->ast.func.params = NULL;
    node->ast.func.body = NULL;
    return node;
}

/**
* @brief Vytvori uzol bloku prikazov (AST_BLOCK)
* @return Ukazovatel na uzol bloku
*/
Ast *ast_block(void) {
    Ast *node = ast_new(AST_BLOCK);
    node->ast.block.statements = NULL;
    return node;
}

/**
* @brief Vytvori uzol deklaracie premennej (AST_ST_VAR)
* @param name Nazov premennej
* @return Ukazovatel na uzol deklaracie premennej
*/
Ast *ast_st_var(char *name) {
    Ast *node = ast_new(AST_ST_VAR);
    node->ast.st_var.name = name;
    node->ast.st_var.varDepth = 0;
    return node;
}

/**
* @brief Vytvori uzol prikazu return (AST_ST_RETURN)
* @param ex Navratovy vyraz
* @return Ukazovatel na uzol prikazu return
*/
Ast *ast_st_return(Ast *ex) {
    Ast *node = ast_new(AST_ST_RETURN);
    node->ast.st_return.ex = ex;
    return node;
}

/**
* @brief Vytvori uzol podmieneneho prikazu if/else (AST_ST_IF)
* @param condition Podmienka
* @param ifBlock Blok prikazov vykonany pri splneni podmienky
* @param elseBlock Blok prikazov vykonany pri nesplneni podmienky
* @return Ukazovatel na uzol podmieneneho prikazu
*/
Ast *ast_st_if(Ast *condition, Ast *ifBlock, Ast *elseBlock) {
    Ast *node = ast_new(AST_ST_IF);
    node->ast.st_if.condition = condition;
    node->ast.st_if.ifBlock = ifBlock;
    node->ast.st_if.elseBlock = elseBlock;
    return node;
}

/**
* @brief Vytvori uzol cyklu while (AST_ST_WHILE)
* @param condition Podmienka cyklu
* @param body Telo cyklu
* @return Ukazovatel na uzol cyklu while
*/
Ast *ast_st_while(Ast *condition, Ast *body) {
    Ast *node = ast_new(AST_ST_WHILE);
    node->ast.st_while.condition = condition;
    node->ast.st_while.body = body;
    return node;
}

/**
* @brief Vytvori uzol priradenia (AST_ST_ASSIGN)
* @param name Nazov premennej
* @param ex Vyraz priradeny premennej
* @return Ukazovatel na uzol priradenia
*/
Ast *ast_st_assign(char *name, Ast *ex) {
    Ast *node = ast_new(AST_ST_ASSIGN);
    node->ast.st_assign.name = name;
    node->ast.st_assign.ex = ex;
    node->ast.st_assign.varDepth = 0;
    return node;
}

/**
* @brief Vytvori uzol obsahujuci vyraz (AST_ST_EX)
* @param ex Vyraz
* @return Ukazovatel na uzol obsahujuci vyraz
*/
Ast *ast_st_ex(Ast *ex) {
    Ast *node = ast_new(AST_ST_EX);
    node->ast.st_ex.ex = ex;
    return node;
}

// ---------------- Expressions ----------------

/**
* @brief Vytvori uzol boolean hodnoty (AST_EX_BOOL)
* @param value Hodnota (true/false)
* @return Ukazovatel na uzol boolean hodnoty
*/
Ast *ast_ex_bool(bool value) {
    Ast *node = ast_new(AST_EX_BOOL);
    node->ast.ex_bool.value = value;
    return node;
}

/**
* @brief Vytvori uzol cisla (AST_EX_NUM)
* @param value Hodnota cisla
* @return Ukazovatel na uzol cisla
*/
Ast *ast_ex_num(double value) {
    Ast *node = ast_new(AST_EX_NUM);
    node->ast.ex_num.value = value;
    return node;
}

/**
* @brief Vytvori uzol retazca (AST_EX_STRING)
* @param value Retazec
* @return Ukazovatel na uzol retazca
*/
Ast *ast_ex_string(char *value) {
    Ast *node = ast_new(AST_EX_STRING);
    node->ast.ex_string.value = value;
    return node;
}

/**
* @brief Vytvori uzol identifikatora lokalnej premennej (AST_EX_ID)
* @param name Nazov premennej
* @param varDepth Hlbka ramca premennej
* @return Ukazovatel na uzol identifikatora lokalnej premennej
*/
Ast *ast_ex_id(char *name, int varDepth) {
    Ast *node = ast_new(AST_EX_ID);
    node->ast.ex_id.name = name;
    node->ast.ex_id.varDepth = varDepth;
    return node;
}

/**
* @brief Vytvori uzol identifikatora globalnej premennej (AST_EX_GID)
* @param name Nazov globalnej premennej
* @return Ukazovatel na uzol identifikatora globalnej premennej
*/
Ast *ast_ex_gid(char *name) {
    Ast *node = ast_new(AST_EX_GID);
    node->ast.ex_gid.name = name;
    return node;
}

/**
* @brief Vytvori uzol binarnej operacie (AST_EX_BINOP)
* @param op Operator
* @param left Lava strana operacie
* @param right Prava strana operacie
* @return Ukazovatel na uzol binarnej operacie
*/
Ast *ast_ex_binop(int op, Ast *left, Ast *right) {
    Ast *node = ast_new(AST_EX_BINOP);
    node->ast.ex_binop.op = op;
    node->ast.ex_binop.left = left;
    node->ast.ex_binop.right = right;
    return node;
}

/**
* @brief Vytvori uzol hodnoty null (AST_EX_NULL)
* @return Ukazovatel na uzol hodnoty null
*/
Ast *ast_ex_null(void) {
    return ast_new(AST_EX_NULL);
}

/**
* @brief Vytvori uzol volania funkcie (AST_EX_FUNC_CALL)
* @param name Nazov funkcie
* @param isGid Priznak globalnej funkcie
* @param args Argumenty funkcie
* @return Ukazovatel na uzol volania funkcie
*/
Ast *ast_ex_func_call(char *name, bool isGid, AstList *args) {
    Ast *node = ast_new(AST_EX_FUNC_CALL);
    node->ast.ex_func_call.name = name;
    node->ast.ex_func_call.isGid = isGid;
    node->ast.ex_func_call.isGetter = false;
    node->ast.ex_func_call.isSetter = false;
    node->ast.ex_func_call.args = args;
    return node;
}

/**
* @brief Vytvori uzol typoveho literalu (AST_EX_TYPE)
* @param type Typovy literal
* @return Ukazovatel na uzol typoveho literalu
*/
Ast *ast_ex_type(AstTypeIs type) {
    Ast *node = ast_new(AST_EX_TYPE);
    node->ast.ex_type.type = type;
    return node;
}

/**
* @brief Vytvori uzol unarneho minusu (AST_EX_NEG)
* @param ex Vyraz
* @return Ukazovatel na uzol unarneho minusu
*/
Ast *ast_ex_neg(Ast *ex) {
    Ast *node = ast_new(AST_EX_NEG);
    node->ast.ex_neg.ex = ex;
    return node;
}

/**
* @brief Vytvori uzol ternarneho operatora (AST_EX_TERNARY)
* @param condition Podmienka
* @param trueExpr Vyraz vykonany pri splneni podmienky
* @param falseExpr Vyraz vykonany pri nesplneni podmienky
* @return Ukazovatel na uzol ternarneho operatora
*/
Ast *ast_ex_ternary(Ast *condition, Ast *trueExpr, Ast *falseExpr) {
    Ast *node = ast_new(AST_EX_TERNARY);
    node->ast.ex_ternary.condition = condition;
    node->ast.ex_ternary.trueExpr = trueExpr;
    node->ast.ex_ternary.falseExpr = falseExpr;
    return node;
}

/**
* @brief Vytvori uzol getter funkcie (AST_GETTER)
* @param name Nazov getter funkcie
* @param isStatic Priznak statickej funkcie
* @param functionDepth Hlbka ramca funkcie
* @param body Telo funkcie
* @return Ukazovatel na uzol getter funkcie
*/
Ast *ast_getter(char *name, bool isStatic, int functionDepth, Ast *body) {
    Ast *node = ast_new(AST_GETTER);

    node->ast.getter.name = name;
    node->ast.getter.isStatic = isStatic;
    node->ast.getter.functionDepth = functionDepth;
    node->ast.getter.body = body;

    return node;
}

/**
* @brief Vytvori uzol setter funkcie (AST_SETTER)
* @param name Nazov setter funkcie
* @param isStatic Priznak statickej funkcie
* @param functionDepth Hlbka ramca funkcie
* @param param Nazov parametra funkcie
* @param body Telo funkcie
* @return Ukazovatel na uzol setter funkcie
*/
Ast *ast_setter(char *name, bool isStatic, int functionDepth, char *param, Ast *body) {
    Ast *node = ast_new(AST_SETTER);

    node->ast.setter.name = name;
    node->ast.setter.isStatic = isStatic;
    node->ast.setter.functionDepth = functionDepth;
    node->ast.setter.param = param;
    node->ast.setter.body = body;
    node->ast.setter.paramDepth = functionDepth;

    return node;
}

// ---------------- List Management ----------------

/**
* @brief Prida uzol na koniec zoznamu AstList
*
* Ak je zoznam prazdny, inicializuje ho novym uzlom, inak novy uzol priradi na koniec zoznamu
*
* @param head Ukazovatel na hlavicku zoznamu
* @param node Uzol pridavany do zoznamu
* @return Ukazovatel na novy uzol v zozname, alebo NULL pri chybe
*/
AstList *ast_list_append(AstList **head, Ast *node) {
    if (head == NULL || node == NULL) {
        return NULL;
    }

    AstList *newItem = (AstList *)xcalloc(1, sizeof(AstList));
    newItem->node = node;
    newItem->next = NULL;

    if (*head == NULL) {
        *head = newItem;
        return newItem;
    }

    AstList *curr = *head;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = newItem;
    return newItem;
}

/**
* @brief Uvolni pamat zoznamu AstList a pamat jeho uzlov
* @param list Ukazovatel na hlavicku zoznamu
*/
void ast_free_list(AstList *list) {
    while (list != NULL) {
        AstList *next = list->next;
        ast_free(list->node);
        free(list);
        list = next;
    }
}

// ---------------- Memory Management ----------------

/**
* @brief Uvolni pamat podstromu
* @param node Ukazovatel na koren podstromu
*/
void ast_free(Ast *node) {
    if (node == NULL) return;

    if (node->type < AST_PROGRAM || node->type >= AST_MAX_TYPE) {
        fprintf(stderr, "DEBUG ast_free: WARNING - invalid node type %d, skipping\n", node->type);
        free(node);
        return;
    }

    switch (node->type) {
        case AST_PROGRAM:
            ast_free_list(node->ast.program.functions);
            break;

        case AST_FUNC:
            if (node->ast.func.name) free(node->ast.func.name);
            ast_free_list(node->ast.func.params);
            ast_free(node->ast.func.body);
            break;

        case AST_GETTER:
            if (node->ast.getter.name) free(node->ast.getter.name);
            ast_free(node->ast.getter.body);
            break;

        case AST_SETTER:
            if (node->ast.setter.name) free(node->ast.setter.name);
            if (node->ast.setter.param) free(node->ast.setter.param);
            ast_free(node->ast.setter.body);
            break;

        case AST_BLOCK:
            ast_free_list(node->ast.block.statements);
            break;

        case AST_ST_VAR:
            if (node->ast.st_var.name) free(node->ast.st_var.name);
            break;

        case AST_ST_RETURN:
            ast_free(node->ast.st_return.ex);
            break;

        case AST_ST_IF:
            ast_free(node->ast.st_if.condition);
            ast_free(node->ast.st_if.ifBlock);
            ast_free(node->ast.st_if.elseBlock);
            break;

        case AST_ST_WHILE:
            ast_free(node->ast.st_while.condition);
            ast_free(node->ast.st_while.body);
            break;

        case AST_ST_ASSIGN:
            if (node->ast.st_assign.name) free(node->ast.st_assign.name);
            ast_free(node->ast.st_assign.ex);
            break;

        case AST_ST_EX:
            ast_free(node->ast.st_ex.ex);
            break;

        case AST_EX_BOOL:
        case AST_EX_NUM:
        case AST_EX_NULL:
        case AST_EX_TYPE:
            break;

        case AST_EX_STRING:
            if (node->ast.ex_string.value) free(node->ast.ex_string.value);
            break;

        case AST_EX_ID:
            if (node->ast.ex_id.name) free(node->ast.ex_id.name);
            break;

        case AST_EX_GID:
            if (node->ast.ex_gid.name) free(node->ast.ex_gid.name);
            break;

        case AST_EX_BINOP:
            ast_free(node->ast.ex_binop.left);
            ast_free(node->ast.ex_binop.right);
            break;

        case AST_EX_FUNC_CALL:
            if (node->ast.ex_func_call.name) free(node->ast.ex_func_call.name);
            ast_free_list(node->ast.ex_func_call.args);
            break;

        case AST_EX_NEG:
            ast_free(node->ast.ex_neg.ex);
            break;

        case AST_EX_TERNARY:
            ast_free(node->ast.ex_ternary.condition);
            ast_free(node->ast.ex_ternary.trueExpr);
            ast_free(node->ast.ex_ternary.falseExpr);
            break;

        default:
            fprintf(stderr, "Internal error: unknown AST node type %d\n", node->type);
            break;
    }
    free(node);
}

// ---------------- Debug Print ----------------

/**
* @brief Pomocna funkcia na pridanie odsadenia
* @param n Pocet odsadeni
*/
static void add_tab(int n) {
    while (n--) fputs("  ", stderr);
}

/**
* @brief Vrati textovu reprezentaciu typu uzla
*
* Vyuziva sa pre ladiaci vypis v ast_print
*
* @param type Typ uzla
* @return Retazec reprezentujuci typ uzla
*/
static const char *type_name(AstType type) {
    switch (type) {
        case AST_PROGRAM:
            return "PROGRAM";
        case AST_FUNC:
            return "FUNC";
        case AST_GETTER:
            return "GETTER";
        case AST_SETTER:
            return "SETTER";
        case AST_BLOCK:
            return "BLOCK";
        case AST_ST_VAR:
            return "ST_VAR";
        case AST_ST_RETURN:
            return "ST_RETURN";
        case AST_ST_IF:
            return "ST_IF";
        case AST_ST_WHILE:
            return "ST_WHILE";
        case AST_ST_ASSIGN:
            return "ST_ASSIGN";
        case AST_ST_EX:
            return "ST_EX";
        case AST_EX_BOOL:
            return "EX_BOOL";
        case AST_EX_NUM:
            return "EX_NUM";
        case AST_EX_STRING:
            return "EX_STRING";
        case AST_EX_ID:
            return "EX_ID";
        case AST_EX_GID:
            return "EX_GID";
        case AST_EX_BINOP:
            return "EX_BINOP";
        case AST_EX_NULL:
            return "EX_NULL";
        case AST_EX_FUNC_CALL:
            return "EX_FUNC_CALL";
        case AST_EX_TYPE:
            return "EX_TYPE";
        default:
            return "UNKNOWN";
    }
}

/**
* @brief Vrati textovu reprezentaciu operatora
*
* Vyuziva sa pre ladiaci vypis v ast_print
*
* @param op Operator
* @return Retazec reprezentujuci operator
*/
static const char *op_name(int op) {
    switch (op) {
        case TOKEN_PLUS:
            return "+";
        case TOKEN_MINUS:
            return "-";
        case TOKEN_MUL:
            return "*";
        case TOKEN_DIV:
            return "/";
        case TOKEN_EQ:
            return "==";
        case TOKEN_NEQ:
            return "!=";
        case TOKEN_LT:
            return "<";
        case TOKEN_LE:
            return "<=";
        case TOKEN_GT:
            return ">";
        case TOKEN_GE:
            return ">=";
        case TOKEN_KW_IS:
            return "is";
        default:
            return "?";
    }
}

/**
* @brief Vrati textovu reprezentaciu datoveho typu
*
* Vyuziva sa pre ladiaci vypis v ast_print
*
* @param type Datovy typ
* @return Retazec reprezentujuci datovy typ
*/
static const char *type_is_name(AstTypeIs type) {
    switch (type) {
        case TYPE_NUM:
            return "NUM";
        case TYPE_STRING:
            return "STRING";
        case TYPE_NULL:
            return "NULL";
        case TYPE_BOOL:
            return "BOOL";
        case TYPE_DYNAMIC:
            return "DYNAMIC";
        default:
            return "UNKNOWN";
    }
}

/**
* @brief Ladiaci vypis abstraktneho syntaktickeho stromu do stderr
* @param node Ukazovatel na koren AST
* @param ind Pocet odsadeni
*/
void ast_print(const Ast *node, int ind) {
    if (node == NULL) {
        add_tab(ind);
        fputs("NULL\n", stderr);
        return;
    }

    add_tab(ind);
    fprintf(stderr, "%s", type_name(node->type));

    switch (node->type) {
        case AST_PROGRAM:
            fputc('\n', stderr);
            for (AstList *it = node->ast.program.functions; it != NULL; it = it->next) {
                ast_print(it->node, ind + 1);
            }
            break;

        case AST_FUNC:
            fprintf(stderr, " name='%s' static=%d funcDepth=%d\n", node->ast.func.name ? node->ast.func.name : "(null)",
                    (int)node->ast.func.isStatic, node->ast.func.functionDepth);
            // parametre
            for (AstList *it = node->ast.func.params; it != NULL; it = it->next) {
                add_tab(ind + 1);
                fputs("param:\n", stderr);
                ast_print(it->node, ind + 2);
            }
            // telo funkcie
            add_tab(ind + 1);
            fputs("body:\n", stderr);
            ast_print(node->ast.func.body, ind + 2);
            break;
        case AST_GETTER:
            fprintf(stderr, " name='%s' static=%d\n", node->ast.getter.name ? node->ast.getter.name : "(null)",
                    (int)node->ast.getter.isStatic);
            add_tab(ind + 1);
            fputs("body:\n", stderr);
            ast_print(node->ast.getter.body, ind + 2);
            break;

        case AST_SETTER:
            fprintf(stderr, " name='%s' static=%d param='%s'\n", node->ast.setter.name ? node->ast.setter.name : "(null)",
                    (int)node->ast.setter.isStatic, node->ast.setter.param ? node->ast.setter.param : "(null)");
            add_tab(ind + 1);
            fputs("body:\n", stderr);
            ast_print(node->ast.setter.body, ind + 2);
            break;

        case AST_BLOCK:
            fputc('\n', stderr);
            for (AstList *it = node->ast.block.statements; it != NULL; it = it->next) {
                ast_print(it->node, ind + 1);
            }
            break;

        case AST_ST_VAR:
            fprintf(stderr, " name='%s'  depth=%d\n", node->ast.st_var.name ? node->ast.st_var.name : "(null)", node->ast.st_var.varDepth);
            break;

        case AST_ST_RETURN:
            if (node->ast.st_return.ex) {
                fputc('\n', stderr);
                add_tab(ind + 1);
                fputs("expr:\n", stderr);
                ast_print(node->ast.st_return.ex, ind + 2);
            } else {
                fprintf(stderr, " (void)\n");
            }
            break;

        case AST_ST_ASSIGN:
            fprintf(stderr, " name='%s' depth=%d\n", node->ast.st_assign.name ? node->ast.st_assign.name : "(null)",
                    node->ast.st_assign.varDepth);
            add_tab(ind + 1);
            fputs("expr:\n", stderr);
            ast_print(node->ast.st_assign.ex, ind + 2);
            break;

        case AST_ST_IF:
            fputs("\n", stderr);
            add_tab(ind + 1);
            fputs("condition:\n", stderr);
            ast_print(node->ast.st_if.condition, ind + 2);
            add_tab(ind + 1);
            fputs("ifBlock:\n", stderr);
            ast_print(node->ast.st_if.ifBlock, ind + 2);
            if (node->ast.st_if.elseBlock) {
                add_tab(ind + 1);
                fputs("elseBlock:\n", stderr);
                ast_print(node->ast.st_if.elseBlock, ind + 2);
            }
            break;

        case AST_ST_WHILE:
            fputs("\n", stderr);
            add_tab(ind + 1);
            fputs("condition:\n", stderr);
            ast_print(node->ast.st_while.condition, ind + 2);
            add_tab(ind + 1);
            fputs("body:\n", stderr);
            ast_print(node->ast.st_while.body, ind + 2);
            break;

        case AST_ST_EX:
            fputc('\n', stderr);
            ast_print(node->ast.st_ex.ex, ind + 1);
            break;

        case AST_EX_BOOL:
            fprintf(stderr, " %s\n", node->ast.ex_bool.value ? "true" : "false");
            break;

        case AST_EX_NUM:
            fprintf(stderr, " %g\n", node->ast.ex_num.value);
            break;

        case AST_EX_STRING:
            fprintf(stderr, " \"%s\"\n", node->ast.ex_string.value ? node->ast.ex_string.value : "");
            break;

        case AST_EX_ID:
            fprintf(stderr, " %s depth=%d\n", node->ast.ex_id.name ? node->ast.ex_id.name : "", node->ast.ex_id.varDepth);
            break;

        case AST_EX_GID:
            fprintf(stderr, " %s\n", node->ast.ex_gid.name ? node->ast.ex_gid.name : "");
            break;

        case AST_EX_BINOP:
            fprintf(stderr, " %s\n", op_name(node->ast.ex_binop.op));
            add_tab(ind + 1);
            fputs("left:\n", stderr);
            ast_print(node->ast.ex_binop.left, ind + 2);
            add_tab(ind + 1);
            fputs("right:\n", stderr);
            ast_print(node->ast.ex_binop.right, ind + 2);
            break;

        case AST_EX_NULL:
            fprintf(stderr, " null\n");
            break;

        case AST_EX_FUNC_CALL:
            fprintf(stderr, " name='%s' isGid=%d\n", node->ast.ex_func_call.name ? node->ast.ex_func_call.name : "(null)",
                    (int)node->ast.ex_func_call.isGid);
            for (AstList *it = node->ast.ex_func_call.args; it != NULL; it = it->next) {
                add_tab(ind + 1);
                fputs("arg:\n", stderr);
                ast_print(it->node, ind + 2);
            }
            break;

        case AST_EX_TYPE:
            fprintf(stderr, " %s\n", type_is_name(node->ast.ex_type.type));
            break;

        case AST_EX_NEG:  // unarne minus
            fputc('\n', stderr);
            add_tab(ind + 1);
            fputs("expr:\n", stderr);
            ast_print(node->ast.ex_neg.ex, ind + 2);
            break;

        case AST_EX_TERNARY:  // ternarny operator
            fputc('\n', stderr);
            add_tab(ind + 1);
            fputs("condition:\n", stderr);
            ast_print(node->ast.ex_ternary.condition, ind + 2);
            add_tab(ind + 1);
            fputs("trueExpr:\n", stderr);
            ast_print(node->ast.ex_ternary.trueExpr, ind + 2);
            add_tab(ind + 1);
            fputs("falseExpr:\n", stderr);
            ast_print(node->ast.ex_ternary.falseExpr, ind + 2);
            break;

        default:
            fprintf(stderr, " (unknown node type %d)\n", node->type);
            break;
    }
}
