// - - - --------------- ast.h -------------- - - -
// Projekt: Implementácia kompilátoru
// Autor: Ondrej Roh·r (xroharo00)


#pragma once
#include <stdbool.h>
#include <stddef.h>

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
    AST_MAX_TYPE,
    AST_EX_NEG,
    AST_EX_TERNARY
} AstType;

typedef enum {
    TYPE_UNKNOWN,
    TYPE_NUM,
    TYPE_STRING,
    TYPE_NULL, 
    TYPE_BOOL,
    TYPE_DYNAMIC,
} AstTypeIs;

typedef struct {
    AstTypeIs type;
} AstExType;

typedef struct Ast Ast;
typedef struct AstList AstList;

struct AstList {
    Ast *node;
    AstList *next;
};

struct Ast {
    AstType type;
    union {
        struct {
            AstList *functions;
        } program;

        struct {
            char *name;
            bool isStatic;
            int functionDepth;
            AstList *params;
            Ast *body;
        } func;

        struct {           
            char *name;
            bool isStatic;
            int functionDepth;
            Ast *body;
        } getter;
        
        struct {
            char *name;
            bool isStatic;
            int functionDepth;
            int paramDepth;
            char *param;
            Ast *body;
        } setter;

        struct {
            AstList *statements;
        } block;

        struct {
            char *name;
            int varDepth;
        } st_var;

        struct {
            char *name;
            Ast *ex;
            int varDepth;
        } st_assign;

        struct {
            Ast *ex;
        } st_return;
        
        struct {
            Ast *condition;
            Ast *ifBlock;
            Ast *elseBlock;
        } st_if;

        struct {
            Ast *condition;
            Ast *body;
        } st_while;

        struct {
            Ast *ex;
        } st_ex;

        struct {
            bool value;
        } ex_bool;
        
        struct {
            double value;
        } ex_num;

        struct {
            float value;
        } ex_float;

        struct {
            char *value;
        } ex_string;

        struct {
            char *name;
            int varDepth;
        } ex_id;

        struct {
            char *name;
        } ex_gid;

        struct {
            int op;
            Ast *left;
            Ast *right;
        } ex_binop;

        struct {
            char *name;
			bool isGid;
            AstList *args;
            bool isGetter;    
            bool isSetter; 
        } ex_func_call;

        struct {
            Ast *ex;
        } ex_neg;

        struct {
            Ast *condition;
            Ast *trueExpr;
            Ast *falseExpr;
        } ex_ternary;

        AstExType ex_type;

    } ast;
};

Ast *astNew (AstType type);

Ast *astProgram (void);

Ast *astFunc (char *name, bool isStatic, int funtionDepth);

Ast *astBlock (void);

Ast *astStVar (char *name);
Ast *astStReturn (Ast *ex);
Ast *astStIf (Ast *condition, Ast *ifBlock, Ast *elseBlock);
Ast *astStWhile (Ast *condition, Ast *body);
Ast *astStAssign (char *name, Ast *ex);
Ast *astStEx (Ast *ex);

Ast *astExBool (bool value);
Ast *astExNum (double value);
Ast *astExString (char *value);
Ast *astExId (char *name, int varDepth);
Ast *astExGid (char *name);
Ast *astExBinop (int op, Ast *left, Ast *right);
Ast *astExNull (void);
Ast *astExFuncCall (char *name, bool isGid, AstList *args);
Ast *ast_ex_type (AstTypeIs type);
Ast *astExNeg(Ast *ex);
Ast *astExTernary(Ast *condition, Ast *trueExpr, Ast *falseExpr);

Ast *astGetter(char *name, bool isStatic, int functionDepth, Ast *body);
Ast *astSetter(char *name, bool isStatic, int functionDepth, char *param, Ast *body);

AstList *astListAppend (AstList **head, Ast *node);
void astFreeList (AstList *list);
void astFree (Ast *node);
void astPrint (const Ast *node, int indent);
