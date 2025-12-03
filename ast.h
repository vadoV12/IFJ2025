/**
* @file ast.h
* @brief Definicie struktur a konstruktorov pre abstraktny syntakticky strom (AST)
*
* @author Ondrej Rohar
*/

#pragma once
#include <stdbool.h>
#include <stddef.h>

/**
* @brief Typy uzlov v syntaktickom abstraktnom strome
*/
typedef enum {
    AST_PROGRAM,
    AST_FUNC,
    AST_GETTER,
    AST_SETTER,
    AST_BLOCK,

    AST_ST_VAR,
    AST_ST_RETURN,
    AST_ST_IF,
    AST_ST_WHILE,
    AST_ST_ASSIGN,
    AST_ST_EX,

    AST_EX_BOOL,
    AST_EX_NUM,
    AST_EX_FLOAT,
    AST_EX_STRING,
    AST_EX_ID,
    AST_EX_GID,
    AST_EX_BINOP,
    AST_EX_NULL,
    AST_EX_FUNC_CALL,
    AST_EX_TYPE,
    AST_EX_NEG,
    AST_EX_TERNARY,
    AST_MAX_TYPE
} AstType;

/**
* @brief Datovy typ vyrazu alebo premennej
*/
typedef enum {
    TYPE_UNKNOWN,
    TYPE_NUM,
    TYPE_STRING,
    TYPE_NULL,
    TYPE_BOOL,
    TYPE_DYNAMIC,
} AstTypeIs;

/**
* @brief Uzol reprezentujuci typovy literal (napr. num, string, null)
*/
typedef struct {
    AstTypeIs type;
} AstExType;

typedef struct Ast Ast;
typedef struct AstList AstList;

/**
* @brief Jednosmerne zretazeny zoznam uzlov
*/
struct AstList {
    Ast *node;
    AstList *next;
};

/**
* @brief Hlavna struktura uzla abstraktneho syntaktickeho stromu.
*/
struct Ast {
    AstType type;
    union {
        /// @brief Uzol reprezentujuci program
        struct {
            AstList *functions;
        } program;

        /// @brief Uzol reprezentujuci funkciu
        struct {
            char *name;
            bool isStatic;
            int functionDepth;
            AstList *params;
            Ast *body;
        } func;

        /// @brief Uzol reprezentujuci getter
        struct {
            char *name;
            bool isStatic;
            int functionDepth;
            Ast *body;
        } getter;

        /// @brief Uzol reprezentujuci setter
        struct {
            char *name;
            bool isStatic;
            int functionDepth;
            int paramDepth;
            char *param;
            Ast *body;
        } setter;

        /// @brief Uzol reprezentujuci blok prikazov
        struct {
            AstList *statements;
        } block;

        /// @brief Uzol reprezentujuci deklaraciu premennej
        struct {
            char *name;
            int varDepth;
        } st_var;

        /// @brief Uzol reprezentujuci priradenie hodnoty do premennej
        struct {
            char *name;
            Ast *ex;
            int varDepth;
        } st_assign;

        /// @brief Uzol reprezentujuci navrat z funkcie
        struct {
            Ast *ex;
        } st_return;

        /// @brief Uzol reprezentujuci podmieneny prikaz if/else
        struct {
            Ast *condition;
            Ast *ifBlock;
            Ast *elseBlock;
        } st_if;

        /// @brief Uzol reprezentujuci cyklus while
        struct {
            Ast *condition;
            Ast *body;
        } st_while;

        /// @brief Uzol reprezentujuci vyraz
        struct {
            Ast *ex;
        } st_ex;

        /// @brief Uzol reprezentujuci boolean hodnotu
        struct {
            bool value;
        } ex_bool;

        /// @brief Uzol reprezentujuci numericku hodnotu
        struct {
            double value;
        } ex_num;

        /// @brief Uzol reprezentujuci hodnotu typu float
        struct {
            float value;
        } ex_float;

        /// @brief Uzol reprezentujuci retazec
        struct {
            char *value;
        } ex_string;

        /// @brief Uzol reprezentujuci identifikator lokalnej premennej
        struct {
            char *name;
            int varDepth;
        } ex_id;

        /// @brief Uzol reprezentujuci identifikator globalnej premennej
        struct {
            char *name;
        } ex_gid;

        /// @brief Uzol reprezentujuci binarnu operaciu
        struct {
            int op;
            Ast *left;
            Ast *right;
        } ex_binop;

        /// @brief Uzol reprezentujuci volanie funkcie
        struct {
            char *name;
            bool isGid;
            AstList *args;
            bool isGetter;
            bool isSetter;
        } ex_func_call;

        /// @brief Uzol reprezentujuci unarne minus
        struct {
            Ast *ex;
        } ex_neg;

        /// @brief Uzol reprezentujuci ternarny operator
        struct {
            Ast *condition;
            Ast *trueExpr;
            Ast *falseExpr;
        } ex_ternary;


        AstExType ex_type;

    } ast;
};

Ast *ast_new(AstType type);

Ast *ast_program(void);

Ast *ast_func(char *name, bool isStatic, int funtionDepth);

Ast *ast_block(void);

Ast *ast_st_var(char *name);
Ast *ast_st_return(Ast *ex);
Ast *ast_st_if(Ast *condition, Ast *ifBlock, Ast *elseBlock);
Ast *ast_st_while(Ast *condition, Ast *body);
Ast *ast_st_assign(char *name, Ast *ex);
Ast *ast_st_ex(Ast *ex);

Ast *ast_ex_bool(bool value);
Ast *ast_ex_num(double value);
Ast *ast_ex_string(char *value);
Ast *ast_ex_id(char *name, int varDepth);
Ast *ast_ex_gid(char *name);
Ast *ast_ex_binop(int op, Ast *left, Ast *right);
Ast *ast_ex_null(void);
Ast *ast_ex_func_call(char *name, bool isGid, AstList *args);
Ast *ast_ex_type(AstTypeIs type);
Ast *ast_ex_neg(Ast *ex);
Ast *ast_ex_ternary(Ast *condition, Ast *trueExpr, Ast *falseExpr);

Ast *ast_getter(char *name, bool isStatic, int functionDepth, Ast *body);
Ast *ast_setter(char *name, bool isStatic, int functionDepth, char *param, Ast *body);

AstList *ast_list_append(AstList **head, Ast *node);
void ast_free_list(AstList *list);
void ast_free(Ast *node);
void ast_print(const Ast *node, int indent);
