// - - - ---------------- ast.h -------------------- - - -
// Author: Ondrej Rohár (xroharo00)

#ifndef AST_H
#define AST_H

#include <stdbool.h>
typedef struct Symbol Symbol;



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
    AST_EX_STRING,
    AST_EX_ID,
    AST_EX_GID,
    AST_EX_BINOP,
    AST_EX_NULL,
    AST_EX_FUNC_CALL,
    AST_EX_TYPE,
    AST_MAX_TYPE
} AstType;

typedef enum {
    TYPE_NUM = 0,
    TYPE_STRING,
    TYPE_NULL,
    TYPE_BOOL,
    TYPE_DYNAMIC,
    TYPE_UNKNOWN
} AstTypeIs;

typedef struct Ast Ast;
typedef struct AstList AstList;

struct AstList {
    Ast *node;
    AstList *next;
};

typedef struct {
    AstList *functions;
} AstProgram;

typedef struct {
    char *name;
    bool isStatic;
    int functionDepth;
    int paramCount;
    AstList *params;
    Ast *body;
    Symbol *definition;  // Ukazovateľ na symbol funkcie
} AstFunc;

typedef struct {
    char *name;
    bool isStatic;
    int functionDepth;
    Ast *body;
} AstGetter;

typedef struct {
    char *name;
    bool isStatic;
    int functionDepth;
    Symbol *param;  // ZMENENÉ: Ukazovateľ na Symbol namiesto char*
    Ast *body;
} AstSetter;

typedef struct {
    AstList *statements;
} AstBlock;

typedef struct {
    Symbol *declaration;  // ZMENENÉ: Ukazovateľ na Symbol namiesto char*
} AstStVar;

typedef struct {
    Ast *ex;
} AstStReturn;

typedef struct {
    Ast *condition;
    Ast *ifBlock;
    Ast *elseBlock;
} AstStIf;

typedef struct {
    Ast *condition;
    Ast *body;
} AstStWhile;

typedef struct {
    Symbol *declaration;  // ZMENENÉ: Ukazovateľ na Symbol namiesto char*
    Ast *ex;
} AstStAssign;

typedef struct {
    Ast *ex;
} AstStEx;

typedef struct {
    bool value;
} AstExBool;

typedef struct {
    double value;
} AstExNum;

typedef struct {
    char *value;
} AstExString;

typedef struct {
    Symbol *declaration;  // ZMENENÉ: Ukazovateľ na Symbol namiesto char*
} AstExId;

typedef struct {
    Symbol *declaration;  // ZMENENÉ: Ukazovateľ na Symbol namiesto char*
} AstExGid;

typedef struct {
    int op;
    Ast *left;
    Ast *right;
} AstExBinop;

typedef struct {
    char *name;
    bool isGid;
    bool isGetter;
    bool isSetter;
    AstList *args;
} AstExFuncCall;

typedef struct {
    AstTypeIs type;
} AstExType;

struct Ast {
    AstType type;
    union {
        AstProgram program;
        AstFunc func;
        AstGetter getter;
        AstSetter setter;
        AstBlock block;
        AstStVar st_var;
        AstStReturn st_return;
        AstStIf st_if;
        AstStWhile st_while;
        AstStAssign st_assign;
        AstStEx st_ex;
        AstExBool ex_bool;
        AstExNum ex_num;
        AstExString ex_string;
        AstExId ex_id;
        AstExGid ex_gid;
        AstExBinop ex_binop;
        AstExFuncCall ex_func_call;
        AstExType ex_type;
    } ast;
};

// Konštruktory
Ast *astNew(AstType type);
Ast *astProgram(void);
Ast *astFunc(char *name, bool isStatic, int functionDepth);
Ast *astGetter(char *name, bool isStatic, int functionDepth, Ast *body);
Ast *astSetter(char *name, bool isStatic, int functionDepth, Symbol *param, Ast *body);  // ZMENENÉ
Ast *astBlock(void);
Ast *astStVar(Symbol *decl);  // ZMENENÉ
Ast *astStReturn(Ast *ex);
Ast *astStIf(Ast *condition, Ast *ifBlock, Ast *elseBlock);
Ast *astStWhile(Ast *condition, Ast *body);
Ast *astStAssign(Symbol *decl, Ast *ex);  // ZMENENÉ
Ast *astStEx(Ast *ex);
Ast *astExBool(bool value);
Ast *astExNum(double value);
Ast *astExString(char *value);
Ast *astExId(Symbol *decl);  // ZMENENÉ
Ast *astExGid(Symbol *decl);  // ZMENENÉ
Ast *astExBinop(int op, Ast *left, Ast *right);
Ast *astExNull(void);
Ast *astExFuncCall(char *name, bool isGid, AstList *args);
Ast *ast_ex_type(AstTypeIs type);

// Práca so zoznamami
AstList *astListAppend(AstList **head, Ast *node);
void astFreeList(AstList *list);

// Správa pamäte
void astFree(Ast *node);

// Debug výpis
void astPrint(const Ast *node, int ind);

#endif // AST_H
