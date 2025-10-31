// - - - ---------------- ast.c -------------------- - - -
// Author: Ondrej Rohįr (xroharo00)

#include "ast.h"
#include "scanner.h"
#include "error.h"
#include <stdlib.h>
#include <stdio.h>

static void *xcalloc (size_t num, size_t size) {
    void *ptr = calloc(num, size);
    if (ptr == NULL) {
        fprintf(stderr, "Internal error: memory allocation failed\n");
        exit(INTERNAL_ERROR);
    }
    return ptr;
}

Ast *astNew (AstType type) {
    Ast *node = (Ast *)xcalloc(1, sizeof(Ast));
    if(node == NULL){
        exit(INTERNAL_ERROR);
    }
    node->type = type;
    return node;
}

Ast *astProgram (void) {
    Ast *node = astNew(AST_PROGRAM);
    node->ast.program.functions = NULL;
    return node;
}

Ast *astFunc (char *name, bool isStatic) {
    Ast *node = astNew(AST_FUNC);
    node->ast.func.name = name;
    node->ast.func.isStatic = isStatic;
    node->ast.func.params = NULL;
    node->ast.func.body = NULL;
    return node;
}

Ast *astBlock (void) {
    Ast *node = astNew(AST_BLOCK);
    node->ast.block.statements = NULL;
    return node;
}

Ast *astStVar (char *name) {
    Ast *node = astNew(AST_ST_VAR);
    node->ast.st_var.name = name;
    return node;
}

Ast *astStReturn (Ast *ex) {
    Ast *node = astNew(AST_ST_RETURN);
    node->ast.st_return.ex = ex;
    return node;
}

Ast *astStIf (Ast *condition, Ast *ifBlock, Ast *elseBlock) {
    Ast *node = astNew(AST_ST_IF);
    node->ast.st_if.condition = condition;
    node->ast.st_if.ifBlock = ifBlock;
    node->ast.st_if.elseBlock = elseBlock;
    return node;
}

Ast *astStWhile (Ast *condition, Ast *body) {
    Ast *node = astNew(AST_ST_WHILE);
    node->ast.st_while.condition = condition;
    node->ast.st_while.body = body;
    return node;
}

Ast *astStAssign (char *name, Ast *ex) {
    //printf("DEBUG: astStAssign - Creating assignment node for '%s'\n", name);
    Ast *node = astNew(AST_ST_ASSIGN);
    node->ast.st_assign.name = name;
    node->ast.st_assign.ex = ex;
    //printf("DEBUG: astStAssign - Successfully created node type %d\n", node->type);
    return node;
}

Ast *astStEx (Ast *ex) {
    Ast *node = astNew(AST_ST_EX);
    node->ast.st_ex.ex = ex;
    return node;
}

// ----------------

Ast *astExBool (bool value) {
    Ast *node = astNew(AST_EX_BOOL);
    node->ast.ex_bool.value = value;
    return node;
}

Ast *astExNum (double value) {
    Ast *node = astNew(AST_EX_NUM);
    node->ast.ex_num.value = value;
    return node;
}

Ast *astExString (char *value) {
    Ast *node = astNew(AST_EX_STRING);
    node->ast.ex_string.value = value;
    return node;
}

Ast *astExId (char *name) {
    Ast *node = astNew(AST_EX_ID);
    node->ast.ex_id.name = name;
    return node;
}

Ast *astExGid (char *name) {
    Ast *node = astNew(AST_EX_GID);
    node->ast.ex_gid.name = name;
    return node;
}

Ast *astExBinop (int op, Ast *left, Ast *right) {
    Ast *node = astNew(AST_EX_BINOP);
    node->ast.ex_binop.op = op;
    node->ast.ex_binop.left = left;
    node->ast.ex_binop.right = right;
    return node;
}

Ast *astExNull (void) {
    return astNew(AST_EX_NULL);
}

Ast *astExFuncCall (char *name, bool isGid, AstList *args) {
    Ast *node = astNew(AST_EX_FUNC_CALL);
    node->ast.ex_func_call.name = name;
    node->ast.ex_func_call.isGid = isGid;  
    node->ast.ex_func_call.args = args;
    return node;
}

Ast *ast_ex_type (AstTypeIs type) {
    Ast *node = astNew(AST_EX_TYPE);
    node->ast.ex_type.type = type;
    return node;
}

Ast *astGetter(char *name, bool isStatic, Ast *body) {
    Ast *node = (Ast *)calloc(1, sizeof(Ast));
    if (node == NULL) return NULL;
    
    node->type = AST_FUNC;  // alebo vytvor nový typ AST_GETTER ak chceš
    node->ast.func.name = name;
    node->ast.func.isStatic = isStatic;
    node->ast.func.params = NULL;  // getter nemá parametre
    node->ast.func.body = body;
    
    return node;
}

Ast *astSetter(char *name, bool isStatic, char *param, Ast *body) {
    Ast *node = (Ast *)calloc(1, sizeof(Ast));
    if (node == NULL) return NULL;
    
    node->type = AST_FUNC; 
    node->ast.func.name = name;
    node->ast.func.isStatic = isStatic;
    
    // Vytvor parameter ako AST uzol
    Ast *paramNode = astExId(param);
    if (paramNode == NULL) {
        free(node);
        return NULL;
    }
    
    // Pridaj parameter do zoznamu
    node->ast.func.params = NULL;
    if (astListAppend(&node->ast.func.params, paramNode) == NULL) {
        astFree(paramNode);
        free(node);
        return NULL;
    }
    
    node->ast.func.body = body;
    
    return node;
}

// ----------------

AstList *astListAppend(AstList **head, Ast *node) {
    if (head == NULL || node == NULL) {
        //printf("DEBUG: astListAppend - ERROR: NULL parameters\n");
        return NULL;
    }

    AstList *newItem = (AstList *)xcalloc(1, sizeof(AstList));
    if (newItem == NULL) {
        //printf("DEBUG: astListAppend - ERROR: Memory allocation failed\n");
        exit(INTERNAL_ERROR);  
    }
    
    newItem->node = node;
    newItem->next = NULL;
    
    //printf("DEBUG: astListAppend - Appending AST node type %d to list\n", node->type);
    
    if (*head == NULL) {
        *head = newItem;
        //printf("DEBUG: astListAppend - Created new list head\n");
        return newItem;
    }
    
    AstList *curr = *head;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = newItem;
    //printf("DEBUG: astListAppend - Added to end of list\n");
    return newItem;
}

void astFreeList (AstList *list) {
    while (list != NULL) {
        AstList *next = list->next;
        astFree(list->node);
        free(list);
        list = next;
    }
}

void astFree (Ast *node) {
    if (node == NULL) return;

     if (node->type < AST_PROGRAM || node->type >= AST_MAX_TYPE) {
        fprintf(stderr, "DEBUG astFree: WARNING - invalid node type %d, skipping\n", node->type);
        return;
    }

    //printf("DEBUG astFree: freeing node type %d\n", node->type);  // PRIDAJ
    switch (node->type) {
        case AST_PROGRAM:
            astFreeList(node->ast.program.functions);
            break;
        case AST_FUNC:
            free(node->ast.func.name);
            astFreeList(node->ast.func.params);
            astFree(node->ast.func.body);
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
            free(node->ast.st_assign.name);
            astFree(node->ast.st_assign.ex);
            break;
        case AST_ST_EX:
            astFree(node->ast.st_ex.ex);
            break;
        case AST_EX_BOOL:
            break;
        case AST_EX_NUM:
            break;
        case AST_EX_FLOAT:
            break;
        case AST_EX_STRING:
            free(node->ast.ex_string.value);
            break;
        case AST_EX_ID:
            free(node->ast.ex_id.name);
            break;
        case AST_EX_GID:
            free(node->ast.ex_gid.name);
            break;
        case AST_EX_BINOP:
            astFree(node->ast.ex_binop.left);
            astFree(node->ast.ex_binop.right);
            break;
        case AST_EX_NULL:
            break;
        case AST_EX_FUNC_CALL:
            free(node->ast.ex_func_call.name);
            astFreeList(node->ast.ex_func_call.args);
            break;
        case AST_EX_TYPE:
            break;
        case AST_MAX_TYPE:
            break;
        
        default:
            fprintf(stderr, "Internal error: unknown AST node type %d\n", node->type);
            //exit(INTERNAL_ERROR);
            break;
    }
    free(node);
}

// --- debug print ---

static void addTab (int n) { while (n--) fputs("\t", stderr); }

static const char *typeName (AstType type) {
    switch (type) {
        case AST_PROGRAM:   return "PROGRAM";
        case AST_FUNC:      return "FUNC";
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
        default:            return "?";
    }
}

static const char *opName (int op) {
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
        default:          return "?";
    }
}

void astPrint (const Ast *node, int ind) {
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
            fprintf(stderr, " name=%s static=%d\n", node->ast.func.name ? node->ast.func.name : "(null)", (int)node->ast.func.isStatic);
            for (AstList *it = node->ast.func.params; it != NULL; it = it->next) {
                addTab(ind + 1);
                fputs("param:\n", stderr);
                astPrint(it->node, ind + 2);
            }
            astPrint(node->ast.func.body, ind + 1);
            break;
        case AST_BLOCK:
            fputc('\n', stderr);
            for (AstList *it = node->ast.block.statements; it != NULL; it = it->next) {
                astPrint(it->node, ind + 1);
            }
            break;
        case AST_ST_VAR:
            fprintf(stderr, " name='%s'\n", node->ast.st_var.name);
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
            fprintf(stderr, " name='%s'\n", node->ast.st_assign.name);
            addTab(ind + 1);
            fputs("rhs:\n", stderr);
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
            fputc('\n',stderr);
            astPrint(node->ast.st_ex.ex, ind + 1);
            break;

        case AST_EX_BOOL:
            fprintf(stderr, " %s\n", node->ast.ex_bool.value ? "true" : "false");
            break;
        case AST_EX_NUM:
            fprintf(stderr, " %g\n", node->ast.ex_num.value);
            break;
        case AST_EX_FLOAT:
            fprintf(stderr, " %g\n", node->ast.ex_float.value);
            break;
        case AST_EX_STRING:
            fprintf(stderr, " \"%s\"\n", node->ast.ex_string.value ? node->ast.ex_string.value : "");
            break;
        case AST_EX_ID:
            fprintf(stderr, " %s\n", node->ast.ex_id.name ? node->ast.ex_id.name : "");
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
            switch (node->ast.ex_type.type) {
                case TYPE_NUM:
                    fprintf(stderr, " TYPE_NUM\n");
                    break;
                case TYPE_STRING:
                    fprintf(stderr, " TYPE_STRING\n");
                    break;
                case TYPE_NULL:
                    fprintf(stderr, " TYPE_NULL\n");
                    break;
                case TYPE_BOOL:
                    fprintf(stderr, "TYPE_NUM\n");
                    break;
                case TYPE_DYNAMIC:
                    fprintf(stderr, "TYPE_DYNAMIC\n");
                    break;
                default:
                    fprintf(stderr, "TYPE_UNKNOWN");
            }
            case AST_MAX_TYPE:
                break;
            break;
    }
}
