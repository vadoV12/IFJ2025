// - - - ---------------- ast.c -------------------- - - -
// Author: Ondrej Rohár (xroharo00)

#include "ast.h"
#include "scanner.h"
#include "error.h"
#include <stdlib.h>
#include <stdio.h>

static void *xcalloc(size_t num, size_t size) {
    void *ptr = calloc(num, size);
    if (ptr == NULL) {
        fprintf(stderr, "Internal error: memory allocation failed\n");
        exit(INTERNAL_ERROR);
    }
    return ptr;
}

Ast *astNew(AstType type) {
    Ast *node = (Ast *)xcalloc(1, sizeof(Ast));
    node->type = type;
    return node;
}

Ast *astProgram(void) {
    Ast *node = astNew(AST_PROGRAM);
    node->ast.program.functions = NULL;
    return node;
}

Ast *astFunc(char *name, bool isStatic, int functionDepth) {
    Ast *node = astNew(AST_FUNC);
    node->ast.func.name = name;
    node->ast.func.isStatic = isStatic;
    node->ast.func.functionDepth = functionDepth;
    node->ast.func.params = NULL;
    node->ast.func.body = NULL;
    return node;
}

Ast *astBlock(void) {
    Ast *node = astNew(AST_BLOCK);
    node->ast.block.statements = NULL;
    return node;
}

Ast *astStVar(char *name) {
    Ast *node = astNew(AST_ST_VAR);
    node->ast.st_var.name = name;
    node->ast.st_var.varDepth = 0;
    return node;
}

Ast *astStReturn(Ast *ex) {
    Ast *node = astNew(AST_ST_RETURN);
    node->ast.st_return.ex = ex;
    return node;
}

Ast *astStIf(Ast *condition, Ast *ifBlock, Ast *elseBlock) {
    Ast *node = astNew(AST_ST_IF);
    node->ast.st_if.condition = condition;
    node->ast.st_if.ifBlock = ifBlock;
    node->ast.st_if.elseBlock = elseBlock;
    return node;
}

Ast *astStWhile(Ast *condition, Ast *body) {
    Ast *node = astNew(AST_ST_WHILE);
    node->ast.st_while.condition = condition;
    node->ast.st_while.body = body;
    return node;
}

Ast *astStAssign(char *name, Ast *ex) {
    Ast *node = astNew(AST_ST_ASSIGN);
    node->ast.st_assign.name = name;
    node->ast.st_assign.ex = ex;
    node->ast.st_assign.varDepth = 0;
    return node;
}

Ast *astStEx(Ast *ex) {
    Ast *node = astNew(AST_ST_EX);
    node->ast.st_ex.ex = ex;
    return node;
}

// ---------------- Expressions ----------------

Ast *astExBool(bool value) {
    Ast *node = astNew(AST_EX_BOOL);
    node->ast.ex_bool.value = value;
    return node;
}

Ast *astExNum(double value) {
    Ast *node = astNew(AST_EX_NUM);
    node->ast.ex_num.value = value;
    return node;
}

Ast *astExFloat(double value) {
  Ast *node = astNew(AST_EX_FLOAT);
  node->ast.ex_float.value = value;
  return node;
}

Ast *astExString(char *value) {
    Ast *node = astNew(AST_EX_STRING);
    node->ast.ex_string.value = value;
    return node;
}

Ast *astExId(char *name, int varDepth) {
    Ast *node = astNew(AST_EX_ID);
    node->ast.ex_id.name = name;
    node->ast.ex_id.varDepth = varDepth;
    return node;
}

Ast *astExGid(char *name) {
    Ast *node = astNew(AST_EX_GID);
    node->ast.ex_gid.name = name;
    return node;
}

Ast *astExBinop(int op, Ast *left, Ast *right) {
    Ast *node = astNew(AST_EX_BINOP);
    node->ast.ex_binop.op = op;
    node->ast.ex_binop.left = left;
    node->ast.ex_binop.right = right;
    return node;
}

Ast *astExNull(void) {
    return astNew(AST_EX_NULL);
}

Ast *astExFuncCall(char *name, bool isGid, AstList *args) {
    Ast *node = astNew(AST_EX_FUNC_CALL);
    node->ast.ex_func_call.name = name;
    node->ast.ex_func_call.isGid = isGid;  
    node->ast.ex_func_call.isGetter = false;  
    node->ast.ex_func_call.isSetter = false; 
    node->ast.ex_func_call.args = args;
    return node;
}

Ast *ast_ex_type(AstTypeIs type) {
    Ast *node = astNew(AST_EX_TYPE);
    node->ast.ex_type.type = type;
    return node;
}

Ast *astExNeg(Ast *ex) {
    Ast *node = astNew(AST_EX_NEG);
    node->ast.ex_neg.ex = ex;
    return node;
}

Ast *astExTernary(Ast *condition, Ast *trueExpr, Ast *falseExpr) {
    Ast *node = astNew(AST_EX_TERNARY);
    node->ast.ex_ternary.condition = condition;
    node->ast.ex_ternary.trueExpr = trueExpr;
    node->ast.ex_ternary.falseExpr = falseExpr;
    return node;
}

Ast *astGetter(char *name, bool isStatic, int functionDepth, Ast *body) {
    Ast *node = astNew(AST_GETTER);
    
    node->ast.getter.name = name;
    node->ast.getter.isStatic = isStatic;
    node->ast.getter.functionDepth = functionDepth;
    node->ast.getter.body = body;
    
    return node;
}

Ast *astSetter(char *name, bool isStatic, int functionDepth, char *param, Ast *body) {
    Ast *node = astNew(AST_SETTER);
    
    node->ast.setter.name = name;
    node->ast.setter.isStatic = isStatic;
    node->ast.setter.functionDepth = functionDepth;
    node->ast.setter.param = param;
    node->ast.setter.body = body;
    node->ast.setter.paramDepth = functionDepth;
    
    return node;
}

// ---------------- List Management ----------------

AstList *astListAppend(AstList **head, Ast *node) {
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

void astFreeList(AstList *list) {
    while (list != NULL) {
        AstList *next = list->next;
        astFree(list->node);
        free(list);
        list = next;
    }
}

// ---------------- Memory Management ----------------

void astFree(Ast *node) {
    if (node == NULL) return;

    if (node->type < AST_PROGRAM || node->type >= AST_MAX_TYPE) {
        fprintf(stderr, "DEBUG astFree: WARNING - invalid node type %d, skipping\n", node->type);
        free(node);
        return;
    }

    switch (node->type) {
        case AST_PROGRAM:
            astFreeList(node->ast.program.functions);
            break;
            
        case AST_FUNC:
            if (node->ast.func.name) free(node->ast.func.name);
            astFreeList(node->ast.func.params);
            astFree(node->ast.func.body);
            break;

        case AST_GETTER:  
            if (node->ast.getter.name) free(node->ast.getter.name);
            astFree(node->ast.getter.body);
            break;

        case AST_SETTER:
            if (node->ast.setter.name) free(node->ast.setter.name);
            if (node->ast.setter.param) free(node->ast.setter.param);
            astFree(node->ast.setter.body);
            break;
            
        case AST_BLOCK:
            astFreeList(node->ast.block.statements);
            break;
            
        case AST_ST_VAR:
            if (node->ast.st_var.name) free(node->ast.st_var.name);
            break;
            
        case AST_ST_RETURN:
            astFree(node->ast.st_return.ex);
            break;
            
        case AST_ST_IF:
            astFree(node->ast.st_if.condition);
            astFree(node->ast.st_if.ifBlock);
            astFree(node->ast.st_if.elseBlock);
            break;
            
        case AST_ST_WHILE:
            astFree(node->ast.st_while.condition);
            astFree(node->ast.st_while.body);
            break;
            
        case AST_ST_ASSIGN:
            if (node->ast.st_assign.name) free(node->ast.st_assign.name);
            astFree(node->ast.st_assign.ex);
            break;
            
        case AST_ST_EX:
            astFree(node->ast.st_ex.ex);
            break;
            
        case AST_EX_BOOL:
        case AST_EX_NUM:
        case AST_EX_FLOAT:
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
            astFree(node->ast.ex_binop.left);
            astFree(node->ast.ex_binop.right);
            break;
            
        case AST_EX_FUNC_CALL:
            if (node->ast.ex_func_call.name) free(node->ast.ex_func_call.name);
            astFreeList(node->ast.ex_func_call.args);
            break;

        case AST_EX_NEG:
            astFree(node->ast.ex_neg.ex);
            break;

        case AST_EX_TERNARY:
            astFree(node->ast.ex_ternary.condition);
            astFree(node->ast.ex_ternary.trueExpr);
            astFree(node->ast.ex_ternary.falseExpr);
            break;
            
        default:
            fprintf(stderr, "Internal error: unknown AST node type %d\n", node->type);
            break;
    }
    free(node);
}

// ---------------- Debug Print ----------------

static void addTab(int n) { 
    while (n--) fputs("  ", stderr); 
}

static const char *typeName(AstType type) {
    switch (type) {
        case AST_PROGRAM:   return "PROGRAM";
        case AST_FUNC:      return "FUNC";
        case AST_GETTER:    return "GETTER";  
        case AST_SETTER:    return "SETTER";
        case AST_BLOCK:     return "BLOCK";
        case AST_ST_VAR:    return "ST_VAR";
        case AST_ST_RETURN: return "ST_RETURN";
        case AST_ST_IF:     return "ST_IF";
        case AST_ST_WHILE:  return "ST_WHILE";
        case AST_ST_ASSIGN: return "ST_ASSIGN";
        case AST_ST_EX:     return "ST_EX";
        case AST_EX_BOOL:   return "EX_BOOL";
        case AST_EX_NUM:    return "EX_NUM";
        case AST_EX_STRING: return "EX_STRING";
        case AST_EX_ID:     return "EX_ID";
        case AST_EX_GID:    return "EX_GID";
        case AST_EX_BINOP:  return "EX_BINOP";
        case AST_EX_NULL:   return "EX_NULL";
        case AST_EX_FUNC_CALL: return "EX_FUNC_CALL";
        case AST_EX_TYPE:   return "EX_TYPE";
        default:            return "UNKNOWN";
    }
}

static const char *opName(int op) {
    switch(op) {
        case TOKEN_PLUS:  return "+";
        case TOKEN_MINUS: return "-";
        case TOKEN_MUL:   return "*";
        case TOKEN_DIV:   return "/";
        case TOKEN_EQ:    return "==";
        case TOKEN_NEQ:   return "!=";
        case TOKEN_LT:    return "<";
        case TOKEN_LE:    return "<=";
        case TOKEN_GT:    return ">";
        case TOKEN_GE:    return ">=";
        case TOKEN_KW_IS: return "is";
        default:          return "?";
    }
}

static const char *typeIsName(AstTypeIs type) {
    switch (type) {
        case TYPE_NUM:    return "NUM";
        case TYPE_STRING: return "STRING";
        case TYPE_NULL:   return "NULL";
        case TYPE_BOOL:   return "BOOL";
        case TYPE_DYNAMIC: return "DYNAMIC";
        default:          return "UNKNOWN";
    }
}

void astPrint(const Ast *node, int ind) {
    if (node == NULL) {
        addTab(ind);
        fputs("NULL\n", stderr);
        return;
    }
    
    addTab(ind);
    fprintf(stderr, "%s", typeName(node->type));

    switch (node->type) {
        case AST_PROGRAM:
            fputc('\n', stderr);
            for (AstList *it = node->ast.program.functions; it != NULL; it = it->next) {
                astPrint(it->node, ind + 1);
            }
            break;
            
        case AST_FUNC:
            fprintf(stderr, " name='%s' static=%d funcDepth=%d\n", 
                    node->ast.func.name ? node->ast.func.name : "(null)", 
                    (int)node->ast.func.isStatic,
                    node->ast.func.functionDepth);
            // parametre
            for (AstList *it = node->ast.func.params; it != NULL; it = it->next) {
                addTab(ind + 1);
                fputs("param:\n", stderr);
                astPrint(it->node, ind + 2);
            }
            // telo funkcie
            addTab(ind + 1);
            fputs("body:\n", stderr);
            astPrint(node->ast.func.body, ind + 2);
            break;
        case AST_GETTER:  
            fprintf(stderr, " name='%s' static=%d\n", 
                    node->ast.getter.name ? node->ast.getter.name : "(null)", 
                    (int)node->ast.getter.isStatic);
            addTab(ind + 1);
            fputs("body:\n", stderr);
            astPrint(node->ast.getter.body, ind + 2);
            break;

        case AST_SETTER:  
            fprintf(stderr, " name='%s' static=%d param='%s'\n", 
                    node->ast.setter.name ? node->ast.setter.name : "(null)", 
                    (int)node->ast.setter.isStatic,
                    node->ast.setter.param ? node->ast.setter.param : "(null)");
            addTab(ind + 1);
            fputs("body:\n", stderr);
            astPrint(node->ast.setter.body, ind + 2);
            break;
            
        case AST_BLOCK:
            fputc('\n', stderr);
            for (AstList *it = node->ast.block.statements; it != NULL; it = it->next) {
                astPrint(it->node, ind + 1);
            }
            break;
            
        case AST_ST_VAR:
            fprintf(stderr, " name='%s'  depth=%d\n", node->ast.st_var.name ? node->ast.st_var.name : "(null)", node->ast.st_var.varDepth);
            break;
            
        case AST_ST_RETURN:
            if (node->ast.st_return.ex) {
                fputc('\n', stderr);
                addTab(ind + 1);
                fputs("expr:\n", stderr);
                astPrint(node->ast.st_return.ex, ind + 2);
            } else {
                fprintf(stderr, " (void)\n");
            }
            break;
            
        case AST_ST_ASSIGN:
            fprintf(stderr, " name='%s' depth=%d\n", node->ast.st_assign.name ? node->ast.st_assign.name : "(null)", node->ast.st_assign.varDepth);
            addTab(ind + 1);
            fputs("expr:\n", stderr);
            astPrint(node->ast.st_assign.ex, ind + 2);
            break;
            
        case AST_ST_IF:
            fputs("\n", stderr);
            addTab(ind + 1);
            fputs("condition:\n", stderr);
            astPrint(node->ast.st_if.condition, ind + 2);
            addTab(ind + 1);
            fputs("ifBlock:\n", stderr);
            astPrint(node->ast.st_if.ifBlock, ind + 2);
            if (node->ast.st_if.elseBlock) {
                addTab(ind + 1);
                fputs("elseBlock:\n", stderr);
                astPrint(node->ast.st_if.elseBlock, ind + 2);
            }
            break;
            
        case AST_ST_WHILE:
            fputs("\n", stderr);
            addTab(ind + 1);
            fputs("condition:\n", stderr);
            astPrint(node->ast.st_while.condition, ind + 2);
            addTab(ind + 1);
            fputs("body:\n", stderr);
            astPrint(node->ast.st_while.body, ind + 2);
            break;
            
        case AST_ST_EX:
            fputc('\n', stderr);
            astPrint(node->ast.st_ex.ex, ind + 1);
            break;

        case AST_EX_BOOL:
            fprintf(stderr, " %s\n", node->ast.ex_bool.value ? "true" : "false");
            break;
            
        case AST_EX_NUM:
            fprintf(stderr, " %g\n", node->ast.ex_num.value);
            break;
            
        case AST_EX_FLOAT:
            fprintf(stderr, " %g (float)\n", node->ast.ex_float.value);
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
            fprintf(stderr, " %s\n", opName(node->ast.ex_binop.op));
            addTab(ind + 1);
            fputs("left:\n", stderr);
            astPrint(node->ast.ex_binop.left, ind + 2);
            addTab(ind + 1);
            fputs("right:\n", stderr);
            astPrint(node->ast.ex_binop.right, ind + 2);
            break;
            
        case AST_EX_NULL:
            fprintf(stderr, " null\n");
            break;
            
        case AST_EX_FUNC_CALL:
            fprintf(stderr, " name='%s' isGid=%d\n", 
                    node->ast.ex_func_call.name ? node->ast.ex_func_call.name : "(null)", 
                    (int)node->ast.ex_func_call.isGid);
            for (AstList *it = node->ast.ex_func_call.args; it != NULL; it = it->next) {
                addTab(ind + 1);
                fputs("arg:\n", stderr);
                astPrint(it->node, ind + 2);
            }
            break;
            
        case AST_EX_TYPE:
            fprintf(stderr, " %s\n", typeIsName(node->ast.ex_type.type));
            break;

        case AST_EX_NEG: // unarne minus
            fputc('\n', stderr);
            addTab(ind + 1);
            fputs("expr:\n", stderr);
            astPrint(node->ast.ex_neg.ex, ind + 2);
            break;

        case AST_EX_TERNARY: // ternarny operator
            fputc('\n', stderr);
            addTab(ind + 1);
            fputs("condition:\n", stderr);
            astPrint(node->ast.ex_ternary.condition, ind + 2);
            addTab(ind + 1);
            fputs("trueExpr:\n", stderr);
            astPrint(node->ast.ex_ternary.trueExpr, ind + 2);
            addTab(ind + 1);
            fputs("falseExpr:\n", stderr);
            astPrint(node->ast.ex_ternary.falseExpr, ind + 2);
            break;
            
        default:
            fprintf(stderr, " (unknown node type %d)\n", node->type);
            break;
    }
}
