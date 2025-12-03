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

Ast *astNew(AstType type);

Ast *astProgram(void);

Ast *astFunc(char *name, bool isStatic, int funtionDepth);

Ast *astBlock(void);

Ast *astStVar(char *name);
Ast *astStReturn(Ast *ex);
Ast *astStIf(Ast *condition, Ast *ifBlock, Ast *elseBlock);
Ast *astStWhile(Ast *condition, Ast *body);
Ast *astStAssign(char *name, Ast *ex);
Ast *astStEx(Ast *ex);

Ast *astExBool(bool value);
Ast *astExNum(double value);
Ast *astExString(char *value);
Ast *astExId(char *name, int varDepth);
Ast *astExGid(char *name);
Ast *astExBinop(int op, Ast *left, Ast *right);
Ast *astExNull(void);
Ast *astExFuncCall(char *name, bool isGid, AstList *args);
Ast *ast_ex_type(AstTypeIs type);
Ast *astExNeg(Ast *ex);
Ast *astExTernary(Ast *condition, Ast *trueExpr, Ast *falseExpr);

Ast *astGetter(char *name, bool isStatic, int functionDepth, Ast *body);
Ast *astSetter(char *name, bool isStatic, int functionDepth, char *param, Ast *body);

AstList *astListAppend(AstList **head, Ast *node);
void astFreeList(AstList *list);
void astFree(Ast *node);
void astPrint(const Ast *node, int indent);
