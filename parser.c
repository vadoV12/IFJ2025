// - - - ---------------- parser.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language
// Author: Ondrej Rohár (xroharo00)
//

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "parser.h"
#include "ast.h"
#include "semantic.h"
#include "utils.h"

// Scope structure definition
struct Scope {
    htab_t *locals;
    struct Scope *parent;
};

// ============================================================================
// FORWARD DECLARATIONS - ALL INTERNAL FUNCTIONS
// ============================================================================

// Initialization and cleanup
static void initBuiltinFunctions(Parser *p);
static void initSymbolTable(Parser *p);
static void freeSymbolTable(Parser *p);

// Symbol table management
static bool addSymbol(Parser *p, const char *name, SymbolType symType, 
                     DataType dataType, bool isGlobal, bool isStatic,
                     int paramCount, Ast *definition);

// Token handling
static error_code updateToken(Parser *p);
static TokenType currentType(Parser *p);
static bool accept(Parser *p, TokenType type);
static void expect(Parser *p, TokenType type);

// Scope management
static void scopePush(Parser *p);
static void scopePop(Parser *p);
static bool scopeAddLocal(Parser *p, const char *name);
//static bool scopeHasLocal(Parser *p, const char *name);
static bool scopeFindAny(Parser *p, const char *name);

// Global variable management
static bool globalAddVar(Parser *p, const char *name);
static bool globalHasVar(Parser *p, const char *name);

// Function table management
static bool funcAdd(Parser *p, const char *name);
//static bool funcHas(Parser *p, const char *name);

// Parsing functions
static void parseProlog(Parser *p);
static void parseClass(Parser *p);
static Ast *parseFunction(Parser *p);
static Ast *parseRegularFunction(Parser *p, bool isStatic, char *name);
static Ast *parseGetter(Parser *p, bool isStatic, char *name);
static Ast *parseSetter(Parser *p, bool isStatic, char *name);
static Ast *parseBlock(Parser *p);
static Ast *parseStatement(Parser *p);
static Ast *parseExpression(Parser *p);
static Ast *parsePrimary(Parser *p);
static Ast *parseTypeLiteral(Parser *p);
static Ast *parseIfjCall(Parser *p);

// Expression parsing helpers
static inline bool isExprEnd(TokenType t);
static inline bool isBinOp(Parser *p, TokenType t);
static int opPrecedence(TokenType t);

// Stack structures for expression parsing
typedef struct {
    Ast **items;
    int size;
    int capacity;
} AstStack;

typedef struct {
    TokenType *items;
    int size;
    int capacity;
} OpStack;

// Stack management functions
static void astStackInit(AstStack *s);
static void astStackFree(AstStack *s);
static void astStackPush(AstStack *s, Ast *new);
static Ast *astStackPop(AstStack *s);

static void opStackInit(OpStack *s);
static void opStackFree(OpStack *s);
static void opStackPush(OpStack *s, TokenType t);
static TokenType opStackPop(OpStack *s);
static TokenType opStackTop(OpStack *s);

static bool reduceOnce(Parser *p, AstStack *values, OpStack *ops);

// ============================================================================
// IMPLEMENTATION
// ============================================================================

// Vkladanie vstavanych funkcii do symtable
static void initBuiltinFunctions(Parser *p) {
    printf("DEBUG: Adding built-in functions to symbol table\n");
    
    // Pôvodné built-in funkcie s prefixom Ifj.
    addSymbol(p, "Ifj.read_str", SYM_BUILTIN, TYPE_STRING, true, true, 0, NULL);
    addSymbol(p, "Ifj.read_num", SYM_BUILTIN, TYPE_NUM, true, true, 0, NULL);
    addSymbol(p, "Ifj.write", SYM_BUILTIN, TYPE_NULL, true, true, 1, NULL);
    addSymbol(p, "Ifj.floor", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    addSymbol(p, "Ifj.str", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    addSymbol(p, "Ifj.length", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    addSymbol(p, "Ifj.substring", SYM_BUILTIN, TYPE_STRING, true, true, 3, NULL);
    addSymbol(p, "Ifj.strcmp", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    addSymbol(p, "Ifj.ord", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    addSymbol(p, "Ifj.chr", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    
    // Built-in funkcie BEZ prefixu
    addSymbol(p, "write", SYM_BUILTIN, TYPE_NULL, true, true, 1, NULL);
    addSymbol(p, "read_str", SYM_BUILTIN, TYPE_STRING, true, true, 0, NULL);
    addSymbol(p, "read_num", SYM_BUILTIN, TYPE_NUM, true, true, 0, NULL);
    addSymbol(p, "floor", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    addSymbol(p, "str", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    addSymbol(p, "length", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    addSymbol(p, "substring", SYM_BUILTIN, TYPE_STRING, true, true, 3, NULL);
    addSymbol(p, "strcmp", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    addSymbol(p, "ord", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    addSymbol(p, "chr", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    
    printf("DEBUG: Added built-in functions with and without Ifj. prefix\n");
    
    // Pridaj do funcTable
    funcAdd(p, "Ifj.read_str");
    funcAdd(p, "Ifj.read_num"); 
    funcAdd(p, "Ifj.write");
    funcAdd(p, "Ifj.floor");
    funcAdd(p, "Ifj.str");
    funcAdd(p, "Ifj.length");
    funcAdd(p, "Ifj.substring");
    funcAdd(p, "Ifj.strcmp");
    funcAdd(p, "Ifj.ord");
    funcAdd(p, "Ifj.chr");
    
    // Pridaj do funcTable aj bez prefixu
    funcAdd(p, "write");
    funcAdd(p, "read_str");
    funcAdd(p, "read_num");
    funcAdd(p, "floor");
    funcAdd(p, "str");
    funcAdd(p, "length");
    funcAdd(p, "substring");
    funcAdd(p, "strcmp");
    funcAdd(p, "ord");
    funcAdd(p, "chr");
    
    printf("DEBUG: Finished adding built-in functions to funcTable\n");
}

static void initSymbolTable(Parser *p) {
    p->symbolTable.symbols = NULL;
    p->symbolTable.count = 0;
}

static void freeSymbolTable(Parser *p) {
    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        Symbol *next = current->next;
        free(current->name);
        free(current);
        current = next;
    }
    p->symbolTable.symbols = NULL;
    p->symbolTable.count = 0;
}

static bool addSymbol(Parser *p, const char *name, SymbolType symType, 
                     DataType dataType, bool isGlobal, bool isStatic,
                     int paramCount, Ast *definition) {
    //printf("DEBUG: addSymbol - Attempting to add: %s (type: %d)\n", name, symType);
    
    // ✅ Kontrola duplicity LEN pre globálne symboly (funkcie, gettery, settery)
    if (symType == SYM_FUNCTION || symType == SYM_BUILTIN || 
        symType == SYM_GETTER || symType == SYM_SETTER) {
        
        Symbol *existing = p->symbolTable.symbols;
        while (existing != NULL) {
            // Kontroluj iba symboly rovnakého globálneho typu
            if ((existing->symType == SYM_FUNCTION || existing->symType == SYM_BUILTIN ||
                 existing->symType == SYM_GETTER || existing->symType == SYM_SETTER) &&
                strcmp(existing->name, name) == 0) {
                //printf("DEBUG: addSymbol - DUPLICATE FUNCTION/GETTER/SETTER: %s\n", name);
                p->error = SEM_REDEF_ERROR;
                return false;
            }
            existing = existing->next;
        }
    }
    
    Symbol *newSym = (Symbol *)calloc(1, sizeof(Symbol));
    /*
    if (!newSym) {
        p->error = INTERNAL_ERROR;
        return false;
    }*/
    
    newSym->name = func_strdup(name);
    newSym->symType = symType;
    newSym->dataType = dataType;
    newSym->isGlobal = isGlobal;
    newSym->isStatic = isStatic;
    newSym->paramCount = paramCount;
    newSym->definition = definition;
    newSym->next = p->symbolTable.symbols;
    p->symbolTable.symbols = newSym;
    p->symbolTable.count++;
    
    //printf("DEBUG: addSymbol - SUCCESSFULLY added: %s\n", name);
    return true;
}

static error_code updateToken(Parser *p) {
    token_free(&p->currentToken);
    error_code status = scanner_next(&p->currentToken);
    
    printf("TOKEN: %d", p->currentToken.type);
    if (p->currentToken.type == TOKEN_ID || p->currentToken.type == TOKEN_GID) {
        printf(" ('%s')", p->currentToken.content.ident ? p->currentToken.content.ident : "NULL");
    }
    printf("\n");
    fflush(stdout);  // ← PRIDAJTE TOTO
    
    if (status != NO_ERROR) {
        printf("DEBUG: scanner_next returned ERROR: %d\n", status);
        fflush(stdout);  // ← A TOTO
        p->error = status;
    }
    return status;
}

static TokenType currentType (Parser *p) {
    return p->currentToken.type;
}

static bool accept (Parser *p, TokenType type) {
    if (p->error != NO_ERROR) {
        //printf("DEBUG: accept - already in error state: %d\n", p->error);
        return false;
    }

    //printf("DEBUG: accept - expecting: %d, current token: %d\n", type, currentType(p));
    
    if (currentType(p) != type) {
        //printf("DEBUG: accept - TOKEN MISMATCH! Expected %d, got %d\n", type, currentType(p));
        return false;
    }

    //printf("DEBUG: accept - token matched, calling updateToken\n");
    error_code status = updateToken(p);
    //printf("DEBUG: accept - updateToken returned: %d\n", status);
    
    if (status != NO_ERROR) {
        //printf("DEBUG: accept - updateToken failed with error: %d\n", status);
        return false;
    }
    
    //printf("DEBUG: accept - SUCCESS for token %d\n", type);
    return true;
}

static void expect (Parser *p, TokenType type) {
    //printf("DEBUG: expect - START - requiring token: %d, current token: %d\n", type, currentType(p));
    
    if(!accept(p, type)) {
        //printf("DEBUG: expect - accept returned false\n");
        if (p->error == NO_ERROR) {
            //printf("DEBUG: expect - SETTING SYNTACTIC ERROR! Expected %d but current token is %d\n", type, currentType(p));
            p->error = SYNTACTIC_ERROR;
        } else {
            //printf("DEBUG: expect - parser already in error state: %d\n", p->error);
        }
    } else {
        //printf("DEBUG: expect - SUCCESS for token %d\n", type);
    }
}

static void scopePush(Parser *p) {
    Scope *newScope = (Scope *)calloc(1, sizeof(Scope));
    if (newScope == NULL) {
        p->error = INTERNAL_ERROR;
        return;
    }
    newScope->locals = htab_init(64);
    if (newScope->locals == NULL) {
        free(newScope);
        p->error = INTERNAL_ERROR;
        return;
    }
    newScope->parent = p->scopeTop;
    p->scopeTop = newScope;
}

static void scopePop(Parser *p) {
    if (p->scopeTop == NULL) {
        return;
    }
    Scope *s = p->scopeTop;
    p->scopeTop = s->parent;
    htab_free(s->locals);
    free(s);
}

static bool scopeAddLocal (Parser *p, const char *name) {
    if (p->scopeTop == NULL) {
        //printf("DEBUG: scopeAddLocal - ERROR: No active scope\n");
        return false;
    }
    if (htab_find(p->scopeTop->locals, name) != NULL) {
        //printf("DEBUG: scopeAddLocal - DUPLICATE in scope: %s\n", name);
        return false;
    }
    (void)htab_lookup_add(p->scopeTop->locals, name);
    //printf("DEBUG: scopeAddLocal - SUCCESS: added %s to scope\n", name);
    return true;
}

/*
static bool scopeHasLocal(Parser *p, const char *name) {
    return p->scopeTop != NULL && htab_find(p->scopeTop->locals, name) != NULL;
}*/

static bool scopeFindAny(Parser *p, const char *name) {
    for (Scope *s = p->scopeTop; s != NULL; s = s->parent) {
        if (htab_find(s->locals, name) != NULL) {
            return true;
        }
    }
    return false;
}

static bool globalAddVar(Parser *p, const char *name) {
    printf("DEBUG: globalAddVar called for '%s'\n", name);
    
    if (htab_find(p->globalVars, name) != NULL) {
        printf("DEBUG: globalAddVar - already exists: '%s'\n", name);
        return false;
    }
    
    htab_pair_t *result = htab_lookup_add(p->globalVars, name);
    if (result == NULL) {
        printf("DEBUG: globalAddVar - htab_lookup_add failed for '%s'\n", name);
        return false;
    }
    
    printf("DEBUG: globalAddVar - SUCCESS for '%s'\n", name);
    return true;
}

static bool globalHasVar(Parser *p, const char *name) {
    return htab_find(p->globalVars, name) != NULL;
}

static bool funcAdd(Parser *p, const char *name) {
    if (htab_find(p->funcTable, name) != NULL) {
        return false;
    }
    (void)htab_lookup_add(p->funcTable, name);
    return true;
}
/*
static bool funcHas (Parser *p, const char *name) {
    // Skontroluj najprv funcTable
    if (htab_find(p->funcTable, name) != NULL) {
        return true;
    }
    
    // Potom skontroluj built-in funkcie v symbol table
    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->symType == SYM_BUILTIN && strcmp(current->name, name) == 0) {
            return true;
        }
        current = current->next;
    }
    
    return false;
}*/

static void parseProlog(Parser *p) {
    expect(p, TOKEN_KW_IMPORT);
    if (p->error) return;
    
    if (currentType(p) != TOKEN_STRING || 
        strcmp(p->currentToken.content.str_val, "ifj25") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    updateToken(p);

    expect(p, TOKEN_KW_FOR);
    if (p->error) return;

    // KONTROLA "Ifj" ako ID
    /*
    if (currentType(p) != TOKEN_ID || 
        strcmp(p->currentToken.content.ident, "Ifj") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }*/
    //updateToken(p);
    expect(p, TOKEN_KW_IFJ);
    if (p->error) return;
    
    expect(p, TOKEN_EOL);
}

static void parseClass(Parser *p) {
    //printf("DEBUG: parseClass - expecting CLASS\n");
    expect(p, TOKEN_KW_CLASS);
    if (p->error) return;

    //printf("DEBUG: parseClass - checking ID 'Program'\n");
    if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL || 
        strcmp(p->currentToken.content.ident, "Program") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    updateToken(p);

    //printf("DEBUG: parseClass - expecting LBRACE\n");
    expect(p, TOKEN_LBRACE);
    if (p->error) return;

    //printf("DEBUG: parseClass - skipping EOLs\n");
    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    if (p->root == NULL) {
        p->root = astProgram();
    }

    //printf("DEBUG: parseClass - starting to parse functions\n");
    while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
        if (currentType(p) == TOKEN_EOL) {
            updateToken(p);
            continue;
        }
        //printf("DEBUG: parseClass - parsing function\n");
        Ast *func = parseFunction(p);
        if (p->error) return;
        if (astListAppend(&p->root->ast.program.functions, func) == NULL) {
            p->error = INTERNAL_ERROR;
            astFree(func);
            return;
        }        
        
        while (currentType(p) == TOKEN_EOL) {
            updateToken(p);
        }
    }

    //printf("DEBUG: parseClass - expecting RBRACE\n");
    expect(p, TOKEN_RBRACE);
}

static Ast *parseBlock(Parser *p) {
    expect(p, TOKEN_LBRACE);
    if (p->error) return NULL;
    
    scopePush(p);
    if (p->error) return NULL;
    
    // Preskočiť EOLy na začiatku bloku
    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }
    
    Ast *block = astBlock();
    if (block == NULL) {
        scopePop(p);
        return NULL;
    }
    
    while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
        //printf("DEBUG: parseBlock - BEFORE parseStatement, current token: %d\n", currentType(p));
        
        Ast *statement = parseStatement(p);
        
        //printf("DEBUG: parseBlock - AFTER parseStatement, current token: %d\n", currentType(p));
        //printf("DEBUG: parseBlock - statement %s\n", statement ? "created" : "NULL");
        
        if (p->error) {
            //printf("DEBUG: parseBlock - parser error: %d\n", p->error);
            //printf("DEBUG: parseBlock - ERROR OCCURRED in parseStatement!\n");
            scopePop(p);
            return NULL;
        }
        
        if (statement != NULL) {
            //printf("DEBUG: parseBlock - Before astListAppend, statement type: %d\n", statement->type);
            
            if (astListAppend(&block->ast.block.statements, statement) == NULL) {
                //printf("DEBUG: parseBlock - ERROR: astListAppend returned NULL\n");
                p->error = INTERNAL_ERROR;
                scopePop(p);
                return NULL;
            }
            
            //printf("DEBUG: parseBlock - After astListAppend - SUCCESS\n");
        }
        
        // Preskočiť EOLy medzi statements (voliteľné)
        // Ak nie je EOL, môže byť hneď RBRACE a to je OK
        while (currentType(p) == TOKEN_EOL) {
            //printf("DEBUG: parseBlock - skipping EOL\n");
            updateToken(p);
        }
        
        // Ak nie je statement a nie je RBRACE/EOF, je to problém
        if (statement == NULL && currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF) {
            //printf("DEBUG: parseBlock - unexpected token after null statement: %d\n", currentType(p));
            p->error = SYNTACTIC_ERROR;
            scopePop(p);
            return NULL;
        }
    }
    
    if (p->error) {
        //printf("DEBUG: parseBlock - ERROR before return: %d\n", p->error);
        scopePop(p);
        return NULL;
    }
    
    expect(p, TOKEN_RBRACE);
    if (p->error) {
        //printf("DEBUG: parseBlock - ERROR in expect RBRACE: %d\n", p->error);
        scopePop(p);
        return NULL;
    }
    
    // Voliteľne preskočiť EOL za RBRACE
    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }
    
    scopePop(p);
    return block;
}

static Ast *parseRegularFunction(Parser *p, bool isStatic, char *funcName) {
    if (!addSymbol(p, funcName, SYM_FUNCTION, TYPE_DYNAMIC, false, isStatic, 0, NULL)) {
        free(funcName);
        if (p->error == NO_ERROR) {
            p->error = SEM_REDEF_ERROR;
        }
        return NULL;
    }

    if (!funcAdd(p, funcName)) {
        p->error = SEM_REDEF_ERROR;
        free(funcName);
        return NULL;
    }

    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(funcName);
        return NULL;
    }

    scopePush(p);
    if (p->error) {
        free(funcName);
        return NULL;
    }

    AstList *params = NULL;
    int paramCount = 0;

    // ⭐⭐ SPRÁVNA ČASŤ - kontrola či nie je hneď RPAREN ⭐⭐
    if (currentType(p) != TOKEN_RPAREN) {
        // Spracuj prvý parameter
        if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
            p->error = SYNTACTIC_ERROR;
            free(funcName);
            scopePop(p);
            return NULL;
        }
        
        char *paramName = p->currentToken.content.ident;
        p->currentToken.content.ident = NULL;

        if(!scopeAddLocal(p, paramName)) {
            p->error = SEM_REDEF_ERROR;
            free(funcName);
            free(paramName);
            scopePop(p);
            astFreeList(params);
            return NULL;
        }

        Ast *paramNode = astExId(paramName);
        if (paramNode == NULL || astListAppend(&params, paramNode) == NULL) {
            p->error = INTERNAL_ERROR;
            free(funcName);
            if (paramNode != NULL) astFree(paramNode);
            scopePop(p);
            astFreeList(params);
            return NULL;
        }

        DataType paramType = TYPE_DYNAMIC;
        if (!addSymbol(p, paramName, SYM_PARAMETER, paramType, false, false, 0, paramNode)) {
            free(funcName);
            //free(paramName);
            //astFree(paramNode);
            scopePop(p);
            astFreeList(params);
            return NULL;
        }
        paramCount++;
        updateToken(p);

        // ⭐⭐ SPRÁVNA ČASŤ - while s kontrolou currentType ⭐⭐
        while (currentType(p) == TOKEN_COMMA) {
            updateToken(p);  // zjedz čiarku
            
            if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                free(funcName);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }
            
            char *paramNames = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;

            if(!scopeAddLocal(p, paramNames)) {
                p->error = SEM_REDEF_ERROR;
                free(funcName);
                free(paramNames);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }

            Ast *newNode = astExId(paramNames);
            if (newNode == NULL || astListAppend(&params, newNode) == NULL) {
                p->error = INTERNAL_ERROR;
                free(funcName);
                if (newNode != NULL) astFree(newNode);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }

            if (!addSymbol(p, paramNames, SYM_PARAMETER, TYPE_UNKNOWN, false, false, 0, newNode)) {
                free(funcName);
                free(paramNames);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }
            paramCount++;
            updateToken(p);  // zjedz parameter
        }
    }

    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(funcName);
        scopePop(p);
        astFreeList(params);
        return NULL;
    }

    Ast *body = parseBlock(p);
    if (p->error) {
        free(funcName);
        scopePop(p);
        astFreeList(params);
        return NULL;
    }

    scopePop(p);

    Ast *func = astFunc(funcName, isStatic);
    func->ast.func.params = params;
    func->ast.func.body = body;

    if (isStatic && strcmp(funcName, "main") == 0 && paramCount == 0) {
        p->sawMain = true;
    }

    
    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->symType == SYM_FUNCTION && strcmp(current->name, funcName) == 0) {
            current->paramCount = paramCount;
            current->definition = func;
            break;
        }
        current = current->next;
    }
    
    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    return func;
}

static Ast *parseFunction(Parser *p) {
    bool isStatic = false;
    if (accept(p, TOKEN_KW_STATIC)) {
        isStatic = true;
    }

    if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    char *funcName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    updateToken(p);

    if (currentType(p) == TOKEN_ASSIGN){
        return parseSetter(p, isStatic, funcName);
    } 
    else if (currentType(p) == TOKEN_LBRACE) {
        return parseGetter(p, isStatic, funcName);
    }
    else {
        return parseRegularFunction(p, isStatic, funcName);
    }
}

static Ast *parseStatement(Parser *p) {
    switch (currentType(p)) {
        case TOKEN_KW_VAR: {
            updateToken(p);
            
            if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;    
            }
            
            char *varName = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);
            
            if (!scopeAddLocal(p, varName)) {
                p->error = SEM_REDEF_ERROR;
                free(varName);
                return NULL;
            }

            if (!addSymbol(p, varName, SYM_VARIABLE, TYPE_UNKNOWN, false, false, 0, NULL)) {
                free(varName);
                if (p->error == NO_ERROR) {
                    p->error = SEM_REDEF_ERROR;
                }
                return NULL;
            }

            if (accept(p, TOKEN_ASSIGN)) {
                Ast *expr = parseExpression(p);
                
                SemanticError semError = check_assignment_operation(p, NULL, expr);
                if (semError != SEM_CHECK_OK) {
                    semantic_print_error(semError, "assignment");
                    p->error = STATIC_SEM_COMPATIBILITY_ERROR;
                    free(varName);
                    astFree(expr);
                    return NULL;
                }

                DataType inferredType = inferTypeFromExpression(expr);
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if (current->symType == SYM_VARIABLE && strcmp(current->name, varName) == 0) {
                        current->dataType = inferredType;
                        break;
                    }
                    current = current->next;
                }
                
                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                    Ast *resultNode = astStAssign(varName, expr);
                    return resultNode;
                } else {
                    p->error = SYNTACTIC_ERROR;
                    free(varName);
                    astFree(expr);
                    return NULL;
                }
            } else {
                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                } else {
                    p->error = SYNTACTIC_ERROR;
                    free(varName);
                    return NULL;
                }
                
                Ast *resultNode = astStVar(varName);
                return resultNode;
            }
        }
        
        case TOKEN_KW_IF: {
            updateToken(p);
            expect(p, TOKEN_LPAREN);
            if (p->error) return NULL;
            
            p->allowIs = true;
            Ast *condition = parseExpression(p);
            p->allowIs = false;
            
            if (p->error) return NULL;
            
            expect(p, TOKEN_RPAREN);
            if (p->error) {
                astFree(condition);
                return NULL;
            }
            
            Ast *ifBlock = parseBlock(p);
            if (p->error) {
                astFree(condition);
                return NULL;
            }
            
            Ast *elseBlock = NULL;
            if (accept(p, TOKEN_KW_ELSE)) {
                elseBlock = parseBlock(p);
                if (p->error) {
                    astFree(condition);
                    astFree(ifBlock);
                    return NULL;
                }
            }
            
            return astStIf(condition, ifBlock, elseBlock);
        }
        
        case TOKEN_KW_WHILE: {
            updateToken(p);
            expect(p, TOKEN_LPAREN);
            if (p->error) return NULL;

            p->allowIs = true;
            Ast *condition = parseExpression(p);
            p->allowIs = false;

            if (p->error) return NULL;
            expect(p, TOKEN_RPAREN);
            if (p->error) {
                astFree(condition);
                return NULL;
            }
            Ast *body = parseBlock(p);
            if (p->error) {
                astFree(condition);
                return NULL;
            }
            return astStWhile(condition, body);
        }
        
        case TOKEN_KW_RETURN: {
            updateToken(p);
            Ast *expr = NULL;
            if (currentType(p) != TOKEN_EOL) {
                expr = parseExpression(p);
                if (p->error) return NULL;
            }
            expect(p, TOKEN_EOL);
            if (p->error) {
                astFree(expr);
                return NULL;
            }
            return astStReturn(expr);
        }
        
        case TOKEN_KW_IFJ: { 
            printf("DEBUG parseStatement: Processing TOKEN_KW_IFJ\n");
            updateToken(p);
            Ast *ifjCall = parseIfjCall(p);
            if (p->error) {
                printf("DEBUG parseStatement: parseIfjCall failed with error %d\n", p->error);
                return NULL;
            }
            printf("DEBUG parseStatement: parseIfjCall success\n");
            return astStEx(ifjCall);
        }

        case TOKEN_GID: {
            bool isGid = (currentType(p) == TOKEN_GID);
            if (!p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            // ✅ NOVÉ: Spracovanie GID.ID syntax (Program.member)
            if (isGid && currentType(p) == TOKEN_DOT) {
                updateToken(p); // Zjedz DOT
                
                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }
                
                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);
                
                // Program.member = value  → setter
                if (accept(p, TOKEN_ASSIGN)) {
                    Ast *expr = parseExpression(p);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFree(expr);
                        return NULL;
                    }
                    
                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFree(expr);
                        return NULL;
                    }
                    
                    // Vytvor volanie settera: member(expr)
                    AstList *args = NULL;
                    if (astListAppend(&args, expr) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        free(memberName);
                        astFree(expr);
                        return NULL;
                    }
                    
                    free(name); // Program prefix ignorujeme
                    printf("DEBUG: Parsed Program.setter = value as setter(%s)\n", memberName);
                    Ast *setterCall = astExFuncCall(memberName, false, args);
                    return astStEx(setterCall);
                }
                
                // Program.member(...)  → volanie funkcie
                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;
                    //int argCount = 0;
                    
                    if (currentType(p) != TOKEN_RPAREN) {
                        Ast *argument = parseExpression(p);
                        if (p->error) {
                            free(name);
                            free(memberName);
                            astFree(argument);
                            return NULL;
                        }
                        if (astListAppend(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            free(memberName);
                            astFree(argument);
                            astFreeList(args);
                            return NULL;
                        }
                        //argCount++;

                        while (currentType(p) == TOKEN_COMMA) {
                            updateToken(p);
                            Ast *nextArgument = parseExpression(p);
                            if (p->error) {
                                free(name);
                                free(memberName);
                                astFreeList(args);
                                return NULL;
                            }
                            if (astListAppend(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(name);
                                free(memberName);
                                astFree(nextArgument);
                                astFreeList(args);
                                return NULL;
                            }
                            //argCount++;
                        }
                    }

                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFreeList(args);
                        return NULL;
                    }
                    
                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFreeList(args);
                        return NULL;
                    }

                    free(name); // Program prefix ignorujeme
                    Ast *funcCall = astExFuncCall(memberName, false, args);
                    return astStEx(funcCall);
                }
                
                // Program.member  → getter call (ako statement)
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    free(memberName);
                    return NULL;
                }
                
                free(name);
                Ast *getterCall = astExFuncCall(memberName, false, NULL);
                return astStEx(getterCall);
            }

            // ✅ PÔVODNÝ KÓD: ID(...) alebo GID(...) - volanie funkcie
            if (currentType(p) == TOKEN_LPAREN) {
                updateToken(p);
                AstList *args = NULL;
               // int argCount = 0;
                
                if (currentType(p) != TOKEN_RPAREN) {
                    Ast *argument = parseExpression(p);
                    if (p->error) {
                        free(name);
                        astFree(argument);
                        return NULL;
                    }
                    if (astListAppend(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        astFree(argument);
                        astFreeList(args);
                        return NULL;
                    }

                    //argCount++;

                    while (currentType(p) == TOKEN_COMMA) {
                        updateToken(p);
                        Ast *nextArgument = parseExpression(p);
                        if (p->error) {
                            free(name);
                            astFreeList(args);
                            return NULL;
                        }
                        if (astListAppend(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            astFree(nextArgument);
                            astFreeList(args);
                            return NULL;
                        }
                        //argCount++;
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }

                Ast *funcCall = astExFuncCall(name, isGid, args);
                return astStEx(funcCall);
            }
            
            // ✅ PÔVODNÝ KÓD: ID = expr alebo GID = expr - priradenie
            else if (accept(p, TOKEN_ASSIGN)) {
                if (isGid) {
                    if (!globalHasVar(p, name)) {
                        if (!globalAddVar(p, name)) {
                            printf("DEBUG: globalAddVar failed for '%s'\n", name);
                            printf("DEBUG: globalAddVar failed for '%s'\n", name);
                            p->error = SEM_REDEF_ERROR;
                            free(name);
                            return NULL;
                        }
                        if (!addSymbol(p, name, SYM_VARIABLE, TYPE_UNKNOWN, true, false, 0, NULL)) {
                            free(name);
                            return NULL;
                        }
                    }
                } else {
                    if (!scopeFindAny(p, name)) {
                        p->error = SEM_UNDEFINED_ERROR;
                        free(name);
                        return NULL;
                    }
                }
                
                Ast *expr = parseExpression(p);
                if (p->error) {
                    free(name);
                    astFree(expr);
                    return NULL;
                }

                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                }

                return astStAssign(name, expr);
            } 
            else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
        }

        case TOKEN_ID: {
            bool isGid = false;
            if (!p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            if (currentType(p) == TOKEN_LPAREN) {
                updateToken(p);
                AstList *args = NULL;
               // int argCount = 0;
                
                if (currentType(p) != TOKEN_RPAREN) {
                    Ast *argument = parseExpression(p);
                    if (p->error) {
                        free(name);
                        astFree(argument);
                        return NULL;
                    }
                    if (astListAppend(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        astFreeList(args);
                        return NULL;
                    }
                    //argCount++;

                    while (currentType(p) == TOKEN_COMMA) {
                        updateToken(p);
                        Ast *nextArgument = parseExpression(p);
                        if (p->error) {
                            free(name);
                            astFreeList(args);
                            return NULL;
                        }
                        if (astListAppend(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            astFree(nextArgument);
                            astFreeList(args);
                            return NULL;
                        }
                        //argCount++;
                    }
                }
                
                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }

                Ast *funcCall = astExFuncCall(name, isGid, args);
                return astStEx(funcCall);
            }
            else if (accept(p, TOKEN_ASSIGN)) {
                if (!scopeFindAny(p, name)) {
                    p->error = SEM_UNDEFINED_ERROR;
                    free(name);
                    return NULL;
                }
                
                Ast *expr = parseExpression(p);
                if (p->error) {
                    free(name);
                    astFree(expr);
                    return NULL;
                }

                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                }

                return astStAssign(name, expr);
            } else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
        }

        default: 
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}
        
// Kompletne opravené parseGetter a parseSetter funkcie pre parser.c

static Ast *parseGetter(Parser *p, bool isStatic, char *name) {
    printf("DEBUG: Parsing getter '%s'\n", name);
    
    // ✅ PRIDANÉ: Kontrola duplicity s funkciami a settermi
    Symbol *existing = p->symbolTable.symbols;
    while (existing != NULL) {
        if (existing->name && strcmp(existing->name, name) == 0) {
            if (existing->symType == SYM_FUNCTION) {
                printf("SEMANTIC: Getter '%s' conflicts with existing function\n", name);
                p->error = SEM_REDEF_ERROR;
                free(name);
                return NULL;
            }
            if (existing->symType == SYM_SETTER) {
                printf("SEMANTIC: Getter '%s' conflicts with existing setter\n", name);
                p->error = SEM_REDEF_ERROR;
                free(name);
                return NULL;
            }
            if (existing->symType == SYM_GETTER) {
                printf("SEMANTIC: Duplicate getter '%s'\n", name);
                p->error = SEM_REDEF_ERROR;
                free(name);
                return NULL;
            }
        }
        existing = existing->next;
    }
    
    // ✅ PRIDANÉ: Gettery môžu byť volané ako funkcie bez parametrov
    // Pridaj do funcTable pre možnosť volania
    if (!funcAdd(p, name)) {
        printf("DEBUG: Failed to add getter '%s' to funcTable\n", name);
        p->error = SEM_REDEF_ERROR;
        free(name);
        return NULL;
    }
    
    // ✅ PRIDANÉ: Getter má vlastný scope (aj keď nemá parametre)
    scopePush(p);
    if (p->error) {
        free(name);
        return NULL;
    }
    
    Ast *body = parseBlock(p);
    if (p->error) {
        free(name);
        scopePop(p);  // ✅ PRIDANÉ: Upratanie scope
        return NULL;
    }
    
    scopePop(p);  // ✅ PRIDANÉ: Pop scope po parsovaní tela
    
    Ast *getterNode = astGetter(name, isStatic, body);
    if (getterNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        astFree(body);
        return NULL;
    }
    
    // ✅ OPRAVENÉ: Getter má 0 parametrov, ale je callable
    if (!addSymbol(p, name, SYM_GETTER, TYPE_DYNAMIC, false, isStatic, 0, getterNode)) {
        free(name);
        astFree(getterNode);
        return NULL;
    }
    
    // ✅ PRIDANÉ: Preskoč voliteľný EOL po getter definícii
    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }
    
    printf("DEBUG: Getter '%s' parsed successfully\n", name);
    return getterNode;
}

static Ast *parseSetter(Parser *p, bool isStatic, char *name) {
    printf("DEBUG: Parsing setter '%s'\n", name);
    
    // Kontrola duplicity - GETTER JE OK, len funkcia a duplicitný setter nie
    Symbol *existing = p->symbolTable.symbols;
    while (existing != NULL) {
        if (existing->name && strcmp(existing->name, name) == 0) {
            if (existing->symType == SYM_FUNCTION) {
                printf("SEMANTIC: Setter '%s' conflicts with existing function\n", name);
                p->error = SEM_REDEF_ERROR;
                free(name);
                return NULL;
            }
            
            if (existing->symType == SYM_SETTER) {
                printf("SEMANTIC: Duplicate setter '%s'\n", name);
                p->error = SEM_REDEF_ERROR;
                free(name);
                return NULL;
            }
        }
        existing = existing->next;
    }
    
    expect(p, TOKEN_ASSIGN);
    if (p->error) {
        free(name);
        return NULL;
    }
    
    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(name);
        return NULL;
    }
    
    if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
        p->error = SYNTACTIC_ERROR;
        free(name);
        return NULL;
    }
    
    // Prevezmi ownership parametra
    char *paramName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    updateToken(p);
    
    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(name);
        free(paramName);
        return NULL;
    }
    
    // Settery môžu byť volané ako funkcie s 1 parametrom
    bool funcAddResult = funcAdd(p, name);
    if (!funcAddResult) {
        Symbol *getterCheck = p->symbolTable.symbols;
        bool hasGetter = false;
        while (getterCheck != NULL) {
            if (getterCheck->name && strcmp(getterCheck->name, name) == 0 && 
                getterCheck->symType == SYM_GETTER) {
                hasGetter = true;
                break;
            }
            getterCheck = getterCheck->next;
        }
        
        if (!hasGetter) {
            printf("DEBUG: Failed to add setter '%s' to funcTable\n", name);
            p->error = SEM_REDEF_ERROR;
            free(name);
            free(paramName);
            return NULL;
        }
        printf("DEBUG: Setter '%s' shares funcTable entry with existing getter\n", name);
    }
    
    scopePush(p);
    if (p->error) {
        free(name);
        free(paramName);
        return NULL;
    }
    
    // Pridaj parameter do scope
    if (!scopeAddLocal(p, paramName)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }
    
    // Pre symbol table musíme vytvoriť kópiu parametra
    char *paramNameForSymbol = func_strdup(paramName);
    if (paramNameForSymbol == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }
    
    // Pre AST musíme vytvoriť kópiu parametra
    char *paramNameForAst = func_strdup(paramName);
    if (paramNameForAst == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(paramNameForSymbol);
        scopePop(p);
        return NULL;
    }
    
    // Vytvor AST uzol pre parameter
    Ast *paramNode = astExId(paramNameForAst);
    if (paramNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(paramNameForSymbol);
        free(paramNameForAst);
        scopePop(p);
        return NULL;
    }
    
    // Pridaj parameter do symbol table
    if (!addSymbol(p, paramNameForSymbol, SYM_PARAMETER, TYPE_UNKNOWN, false, false, 0, paramNode)) {
        free(name);
        free(paramName);
        // paramNameForSymbol už vlastní addSymbol
        astFree(paramNode); // Toto uvoľní paramNameForAst
        scopePop(p);
        return NULL;
    }
    
    // Parse telo settera
    Ast *body = parseBlock(p);
    if (p->error) {
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }
    
    scopePop(p);
    
    // astSetter dostane DUPLIKÁT pôvodného mena parametra
    char *setterParamName = func_strdup(paramName);
    if (setterParamName == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        astFree(body);
        return NULL;
    }
    
    // Vytvor setter AST uzol
    Ast *setterNode = astSetter(name, isStatic, setterParamName, body);
    if (setterNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(setterParamName);
        astFree(body);
        return NULL;
    }
    
    // Uvoľníme pôvodný paramName - už ho nikde nepoužijeme
    free(paramName);
    
    // Pridaj setter do symbol table
    if (!addSymbol(p, name, SYM_SETTER, TYPE_NULL, false, isStatic, 1, setterNode)) {
        // name už vlastní setterNode, netreba free
        // setterParamName už vlastní setterNode, netreba free
        astFree(setterNode); // Toto uvoľní všetko
        return NULL;
    }
    
    // Preskoč voliteľné EOL
    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }
    
    printf("DEBUG: Setter '%s' parsed successfully\n", name);
    return setterNode;
}
// --------------------------- EXPRESSION -------------------------------

static inline bool isExprEnd(TokenType t) {
    switch (t) {
        case TOKEN_EOF:
        case TOKEN_EOL:
        case TOKEN_COMMA:
        case TOKEN_RPAREN:
        case TOKEN_RBRACE:
            return true;
        default:
            return false;
    }
}

static inline bool isBinOp(Parser *p, TokenType t) {
    switch (t) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_MUL:
        case TOKEN_DIV:
        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_LT:
        case TOKEN_LE:
        case TOKEN_GT:
        case TOKEN_GE:
            return true;
        case TOKEN_KW_IS:
            return p->allowIs;
        default:
            return false;
    }
}

static int opPrecedence(TokenType t) {
    switch (t) {
        case TOKEN_MUL:
        case TOKEN_DIV:
            return 3;
        case TOKEN_PLUS:
        case TOKEN_MINUS:
            return 2;
        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_LT:
        case TOKEN_LE:
        case TOKEN_GT:
        case TOKEN_GE:
        case TOKEN_KW_IS:
            return 1;
        default:
            return -1;
    }
}

// Kompletná opravená verzia parsePrimary s podporou ID.ID aj GID.ID syntax
// Pre parser.c

static Ast *parsePrimary(Parser *p) {
    printf("DEBUG: parsePrimary START, token=%d\n", currentType(p));
    
    switch (currentType(p)) {
        case TOKEN_INT: {
            double value = (double)p->currentToken.content.int_val;
            updateToken(p);
            return astExNum(value);
        }
        
        case TOKEN_FLOAT: {
            double value = p->currentToken.content.float_val;
            updateToken(p);
            return astExNum(value);
        }
        
        case TOKEN_STRING: {
            if (p->currentToken.content.str_val == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *value = p->currentToken.content.str_val;
            p->currentToken.content.str_val = NULL;
            updateToken(p);
            return astExString(value);
        }
        
        case TOKEN_KW_NULL: {
            updateToken(p);
            return astExNull();
        }
        
        case TOKEN_KW_TRUE: {
            updateToken(p);
            return astExBool(true);
        }
        
        case TOKEN_KW_FALSE: {
            updateToken(p);
            return astExBool(false);
        }
        
        case TOKEN_LPAREN: {
            updateToken(p);
            Ast *expr = parseExpression(p);
            if (p->error) return NULL;
            expect(p, TOKEN_RPAREN);
            if (p->error) {
                astFree(expr);
                return NULL;
            }
            return expr;
        }
        
        case TOKEN_KW_IFJ: {
            updateToken(p);
            return parseIfjCall(p);
        }
        
        case TOKEN_ID: {
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            // ✅ PRIDANÉ: Kontrola pre ID.ID syntax (Program.status)
            if (currentType(p) == TOKEN_DOT) {
                printf("DEBUG: Found ID.DOT, checking if it's qualified member access\n");
                updateToken(p); // Zjedz DOT
                
                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }
                
                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);
                
                printf("DEBUG: Parsed %s.%s\n", name, memberName);
                
                // Teraz máme Class.member
                // Skontroluj či nasledujú zátvorky
                if (accept(p, TOKEN_LPAREN)) {
                    // Class.member(...) - volanie funkcie/settera
                    AstList *args = NULL;
                    int argCount = 0;
                    
                    if (currentType(p) != TOKEN_RPAREN) {
                        Ast *argument = parseExpression(p);
                        if (p->error) {
                            free(name);
                            free(memberName);
                            astFree(argument);
                            return NULL;
                        }
                        if (astListAppend(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            free(memberName);
                            astFreeList(args);
                            return NULL;
                        }
                        argCount = 1;
                        
                        while (currentType(p) == TOKEN_COMMA) {
                            updateToken(p);
                            Ast *nextArgument = parseExpression(p);
                            if (p->error) {
                                free(name);
                                free(memberName);
                                astFreeList(args);
                                return NULL;
                            }
                            if (astListAppend(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(name);
                                free(memberName);
                                astFree(nextArgument);
                                astFreeList(args);
                                return NULL;
                            }
                            argCount++;
                        }
                    }
                    
                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFreeList(args);
                        return NULL;
                    }
                    
                    // Ignorujeme Class prefix, voláme len memberName
                    free(name);
                    printf("DEBUG: Parsed ID.member() call: %s with %d args\n", memberName, argCount);
                    return astExFuncCall(memberName, false, args);
                    
                } else {
                    // Class.member - getter bez zátvoriek
                    free(name);
                    printf("DEBUG: Parsed ID.member getter: %s\n", memberName);
                    return astExFuncCall(memberName, false, NULL);
                }
            }

            // Pôvodný ID syntax (bez DOT)
            if (accept(p, TOKEN_LPAREN)) {
                // ID(...) - volanie funkcie/gettera/settera
                AstList *args = NULL;
               // int argCount = 0;

                if (currentType(p) != TOKEN_RPAREN) {
                    Ast *argument = parseExpression(p);
                    if (p->error) {
                        free(name);
                        astFree(argument);
                        return NULL;
                    }
                    if (astListAppend(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        astFreeList(args);
                        return NULL;
                    }
                    //argCount = 1;
                    
                    while (currentType(p) == TOKEN_COMMA) {
                        updateToken(p);
                        Ast *nextArgument = parseExpression(p);
                        if (p->error) {
                            free(name);
                            astFreeList(args);
                            return NULL;
                        }
                        if (astListAppend(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            astFree(nextArgument);
                            astFreeList(args);
                            return NULL;
                        }
                        //argCount++;
                    }
                }
                
                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                
                return astExFuncCall(name, false, args);
            }
            
            // ID bez zátvoriek - lokálna premenná alebo getter
            if (!scopeFindAny(p, name)) {
                // Skús nájsť getter s týmto menom
                Symbol *sym = NULL;
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if (current->name && strcmp(current->name, name) == 0 &&
                        current->symType == SYM_GETTER) {
                        sym = current;
                        break;
                    }
                    current = current->next;
                }
                
                if (sym != NULL) {
                    // Je to getter - volaj ho bez argumentov
                    printf("DEBUG: ID '%s' is getter, calling without args\n", name);
                    return astExFuncCall(name, false, NULL);
                }
                
                // Nie je ani premenná ani getter
                p->error = SEM_UNDEFINED_ERROR;
                free(name);
                return NULL;
            }
            
            return astExId(name);
        }
        
        case TOKEN_GID: {
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *gidName = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            // ✅ Kontrola pre GID.ID syntax
            if (currentType(p) == TOKEN_DOT) {
                updateToken(p); // Zjedz DOT
                
                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(gidName);
                    return NULL;
                }
                
                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);
                
                if (accept(p, TOKEN_LPAREN)) {
                    // GID.member(...) - volanie funkcie/settera
                    AstList *args = NULL;
                    int argCount = 0;
                    
                    if (currentType(p) != TOKEN_RPAREN) {
                        Ast *argument = parseExpression(p);
                        if (p->error) {
                            free(gidName);
                            free(memberName);
                            astFree(argument);
                            return NULL;
                        }
                        if (astListAppend(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(gidName);
                            free(memberName);
                            astFreeList(args);
                            return NULL;
                        }
                        argCount = 1;
                        
                        while (currentType(p) == TOKEN_COMMA) {
                            updateToken(p);
                            Ast *nextArgument = parseExpression(p);
                            if (p->error) {
                                free(gidName);
                                free(memberName);
                                astFreeList(args);
                                return NULL;
                            }
                            if (astListAppend(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(gidName);
                                free(memberName);
                                astFree(nextArgument);
                                astFreeList(args);
                                return NULL;
                            }
                            argCount++;
                        }
                    }
                    
                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(gidName);
                        free(memberName);
                        astFreeList(args);
                        return NULL;
                    }
                    
                    free(gidName);
                    printf("DEBUG: Parsed GID.member() call: %s with %d args\n", memberName, argCount);
                    return astExFuncCall(memberName, false, args);
                    
                } else {
                    // GID.member - getter bez zátvoriek
                    free(gidName);
                    printf("DEBUG: Parsed GID.member getter: %s\n", memberName);
                    return astExFuncCall(memberName, false, NULL);
                }
            }
            
            // Pôvodný GID syntax (bez DOT)
            if (accept(p, TOKEN_LPAREN)) {
                AstList *args = NULL;
                //int argCount = 0;

                if (currentType(p) != TOKEN_RPAREN) {
                    Ast *argument = parseExpression(p);
                    if (p->error) {
                        free(gidName);
                        astFree(argument);
                        return NULL;
                    }
                    if (astListAppend(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(gidName);
                        astFreeList(args);
                        return NULL;
                    }
                    //argCount = 1;
                    
                    while (currentType(p) == TOKEN_COMMA) {
                        updateToken(p);
                        Ast *nextArgument = parseExpression(p);
                        if (p->error) {
                            free(gidName);
                            astFreeList(args);
                            return NULL;
                        }
                        if (astListAppend(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(gidName);
                            astFree(nextArgument);
                            astFreeList(args);
                            return NULL;
                        }
                        //argCount++;
                    }
                }
                
                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(gidName);
                    astFreeList(args);
                    return NULL;
                }
                
                return astExFuncCall(gidName, true, args);
            }
            
            // GID bez zátvoriek - globálna premenná
            if (!globalHasVar(p, gidName)) {
                globalAddVar(p, gidName);
            }
            return astExGid(gidName);
        }
        
        default:
            printf("DEBUG: parsePrimary - unexpected token %d\n", currentType(p));
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}

static Ast *parseIfjCall(Parser *p) {
    
    //printf("DEBUG: parseIfjCall - ENTERED, current token: %d\n", currentType(p));
    
    // Očakávame DOT za Ifj
    expect(p, TOKEN_DOT);
    if (p->error) return NULL;
    
    // Názov metódy (write, read_str, etc.)
    if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    
    char *methodName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;  // Prevzatie vlastníctva
    updateToken(p);
    
    // Zátvorky s parametrami
    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(methodName);
        return NULL;
    }
    
    AstList *args = NULL;
    int argCount = 0;
    
    // Spracuj parametre
    if (currentType(p) != TOKEN_RPAREN) {
        Ast *argument = parseExpression(p);
        //printf("DEBUG: parseIfjCall - After parseExpression, current token: %d\n", currentType(p));
        
        if (p->error) {
            free(methodName);
            astFree(argument);
            return NULL;
        }
        
        if (astListAppend(&args, argument) == NULL) {
            p->error = INTERNAL_ERROR;
            free(methodName);
            astFree(argument);
            astFreeList(args);
            return NULL;
        }
        argCount++;
        
        while (accept(p, TOKEN_COMMA)) {
           // //printf("DEBUG: parseIfjCall - Inside while comma loop, current token: %d\n", currentType(p));
            
            Ast *nextArgument = parseExpression(p);
            if (p->error) {
                free(methodName);
                astFreeList(args);
                return NULL;
            }
            
            if (astListAppend(&args, nextArgument) == NULL) {
                p->error = INTERNAL_ERROR;
                free(methodName);
                astFree(nextArgument);
                astFreeList(args);
                return NULL;
            }
            argCount++;
        }
    }
    
    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(methodName);
        astFreeList(args);
        return NULL;
    }
    
    // Vytvor plný názov funkcie
    char *fullName;
    if (func_asprintf(&fullName, "Ifj.%s", methodName) == -1) {
        p->error = INTERNAL_ERROR;
        free(methodName);
        astFreeList(args);
        return NULL;
    }

    
    //printf("DEBUG: Ifj call %s with %d arguments\n", fullName, argCount);
    
    // Vyhľadaj funkciu v tabuľke symbolov
    Symbol *funcSymbol = NULL;
    Symbol *currentSym = p->symbolTable.symbols;
    while (currentSym != NULL) {
        if (currentSym->symType == SYM_BUILTIN && strcmp(currentSym->name, fullName) == 0) {
            funcSymbol = currentSym;
            break;
        }
        currentSym = currentSym->next;
    }
    
    if (!funcSymbol) {
        //printf("DEBUG: Ifj method %s not found in symbol table\n", fullName);
        p->error = SEM_UNDEFINED_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }
    
    // Kontrola počtu parametrov
    if (funcSymbol->paramCount != argCount) {
        //printf("DEBUG: Parameter count mismatch for %s: expected %d, got %d\n", fullName, funcSymbol->paramCount, argCount);
        p->error = STATIC_SEM_PARAM_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }
    
    //printf("DEBUG: Ifj call %s validated successfully\n", fullName);
    
    // Vytvor AST uzol pre volanie funkcie
    Ast *result = astExFuncCall(fullName, false, args);
    
    // Ak astExFuncCall zlyhá
    if (!result) {
        p->error = INTERNAL_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }
    
    // Upratanie
    // POZNÁMKA: Ak astExFuncCall NEKOPÍRUJE fullName, ale len ukladá pointer,
    // potom NESMIEŠ volať free(fullName). Skontroluj implementáciu astExFuncCall!
    // Ak kopíruje, odkomentuj nasledujúci riadok:
    // free(fullName);
    
    free(methodName);
    
    // POZNÁMKA: args už vlastní Ast uzol, takže ich NEVOĽAJ astFreeList(args)
    
    return result;
}



static void astStackInit(AstStack *s) {
    s->items = NULL;
    s->size = 0;
    s->capacity = 0;
}

static void astStackFree(AstStack *s) {
    if (s->items) {
        free(s->items);
        s->items = NULL;
    }
    s->size = 0;
    s->capacity = 0;
}

static void astStackPush(AstStack *s, Ast *new) {
    if (s->size >= s->capacity) {
        int newCapacity = (s->capacity == 0) ? 4 : s->capacity * 2;
        Ast **tmp = (Ast**)realloc(s->items, newCapacity * sizeof(Ast *));
        if (tmp == NULL) {
            fprintf(stderr, "Internal error: memory allocation failed\n");
            exit(INTERNAL_ERROR);
        }
        s->items = tmp;
        s->capacity = newCapacity;
    }
    s->items[s->size++] = new;
}

static Ast *astStackPop(AstStack *s) {
    if (s->size == 0) {
        return NULL;
    }
    return s->items[--s->size];
}

static void opStackInit(OpStack *s) {
    s->items = NULL;
    s->size = 0;
    s->capacity = 0;
}

static void opStackFree(OpStack *s) {
    if (s->items) {
        free(s->items);
        s->items = NULL;
    }
    s->size = 0;
    s->capacity = 0;
}

static void opStackPush(OpStack *s, TokenType t) {
    if (s->size >= s->capacity) {
        int newCapacity = (s->capacity == 0) ? 4 : s->capacity * 2;
        TokenType *tmp = (TokenType*)realloc(s->items, newCapacity * sizeof(TokenType));
        if (tmp == NULL) {
            fprintf(stderr, "Internal error: memory allocation failed\n");
            exit(INTERNAL_ERROR);
        }
        s->items = tmp;
        s->capacity = newCapacity;
    }
    s->items[s->size++] = t;
}

static TokenType opStackPop(OpStack *s) {
    if (s->size == 0) {
        return TOKEN_INVALID;
    }
    return s->items[--s->size];
}

static TokenType opStackTop(OpStack *s) {
    return (s->size ? s->items[s->size - 1] : TOKEN_INVALID);
}

static bool reduceOnce(Parser *p, AstStack *values, OpStack *ops) {
    TokenType op = opStackPop(ops);
    Ast *rhs = astStackPop(values);
    Ast *lhs = astStackPop(values);
    
    if (op == TOKEN_INVALID || rhs == NULL || lhs == NULL) {
        p->error = SYNTACTIC_ERROR;
        if (rhs) astFree(rhs);
        if (lhs) astFree(lhs);
        return false;
    }
    
    // Vytvor nový uzol PRED sémantickou kontrolou
    Ast *newNode = astExBinop(op, lhs, rhs);
    if (newNode == NULL) {
        p->error = INTERNAL_ERROR;
        return false;
    }
    
    // Sémantická kontrola
    SemanticError semError = check_binary_operation(p, op, lhs, rhs);
    if (semError != SEM_CHECK_OK) {
        semantic_print_error(semError, "binary operation");
        p->error = STATIC_SEM_COMPATIBILITY_ERROR;
        astFree(newNode);  // Toto uvoľní aj lhs a rhs
        return false;
    }
    
    astStackPush(values, newNode);
    return true;
}

static Ast *parseTypeLiteral(Parser *p) {
    switch (currentType(p)) {
        case TOKEN_KW_NUM: {
            updateToken(p);
            return ast_ex_type(TYPE_NUM);
        }
        case TOKEN_KW_STRING_T: {
            updateToken(p);
            return ast_ex_type(TYPE_STRING);
        }
        case TOKEN_KW_NULL_T: {
            updateToken(p);
            return ast_ex_type(TYPE_NULL);
        }
        default:
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}

static Ast *parseExpression(Parser *p) {
    printf("DEBUG: parseExpression - START, current token: %d\n", currentType(p));
    
    AstStack values;
    astStackInit(&values);
    OpStack ops;
    opStackInit(&ops);

    Ast *first = parsePrimary(p);
    printf("DEBUG: parseExpression - after parsePrimary, current token: %d\n", currentType(p));
    
    if (p->error) {
        printf("DEBUG: parseExpression - ERROR in parsePrimary, error=%d\n", p->error);
        astStackFree(&values);
        opStackFree(&ops);
        return NULL;
    }
    
    astStackPush(&values, first);
    printf("DEBUG: parseExpression - pushed first to stack\n");

    for (;;) {
        TokenType t = currentType(p);
        printf("DEBUG: parseExpression - loop start, token=%d\n", t);
        
        if (isExprEnd(t)) {
            printf("DEBUG: parseExpression - isExprEnd=true, breaking\n");
            break;
        }
        if (!isBinOp(p, t)) {
            printf("DEBUG: parseExpression - not binop, breaking\n");
            break;
        }

        int precNew = opPrecedence(t);
        
        if (precNew < 0) {
            p->error = SYNTACTIC_ERROR;
            for (int i = 0; i < values.size; i++) {
                astFree(values.items[i]);
            }
            astStackFree(&values);
            opStackFree(&ops);
            return NULL;
        }

        while (ops.size > 0) {
            TokenType top = opStackTop(&ops);
            int precTop = opPrecedence(top);
            if (precTop < 0) {
                p->error = SYNTACTIC_ERROR;
                for (int i = 0; i < values.size; i++) {
                    astFree(values.items[i]);
                }
                astStackFree(&values);
                opStackFree(&ops);
                return NULL;
            }

            bool reduce = (precTop > precNew) || (precTop == precNew);
            if (!reduce) {
                break;
            }

            if (!reduceOnce(p, &values, &ops)) {
                for (int i = 0; i < values.size; i++) {
                    astFree(values.items[i]);
                }
                astStackFree(&values);
                opStackFree(&ops);
                return NULL;
            }

            if (p->error) {
                for (int i = 0; i < values.size; i++) {
                    astFree(values.items[i]);
                }
                astStackFree(&values);
                opStackFree(&ops);
                return NULL;
            }
        }

        opStackPush(&ops, t);
        updateToken(p);

        Ast *rhs = NULL;
        if (t == TOKEN_KW_IS) {
            rhs = parseTypeLiteral(p);
        } else {
            rhs = parsePrimary(p);
        }

        if (p->error) {
            if (rhs) astFree(rhs);
            for (int i = 0; i < values.size; i++) {
                astFree(values.items[i]);
            }
            astStackFree(&values);
            opStackFree(&ops);
            return NULL;
        }
        astStackPush(&values, rhs);
    }

    while (ops.size > 0) {
        if (!reduceOnce(p, &values, &ops)) {
            for (int i = 0; i < values.size; i++) {
                astFree(values.items[i]);
            }
            astStackFree(&values);
            opStackFree(&ops);
            return NULL;
        }
        if (p->error) {
            for (int i = 0; i < values.size; i++) {
                astFree(values.items[i]);
            }
            astStackFree(&values);
            opStackFree(&ops);
            return NULL;
        }
    }

    if (values.size != 1) {
        printf("DEBUG: parseExpression - ERROR: values.size=%d, expected 1\n", values.size);
        p->error = SYNTACTIC_ERROR;
        for (int i = 0; i < values.size; i++) {
            astFree(values.items[i]);
        }
        astStackFree(&values);
        opStackFree(&ops);
        return NULL;
    }

    Ast *result = astStackPop(&values);
    printf("DEBUG: parseExpression - SUCCESS, returning result=%p\n", (void*)result);
    astStackFree(&values);
    opStackFree(&ops);
    return result;
}

// ============================================================================
// PUBLIC API IMPLEMENTATION
// ============================================================================

void parserInit(Parser *p) {
    if (p == NULL) return;
    
    p->funcTable = htab_init(128);
    p->globalVars = htab_init(128);
    p->scopeTop = NULL;
    
    p->error = NO_ERROR;
    p->currentToken.type = TOKEN_INVALID;
    p->currentToken.content.ident = NULL;
    p->root = NULL;
    p->allowIs = false;
    p->sawMain = false;

    initSymbolTable(p);
    initBuiltinFunctions(p);
}

void parserFree(Parser *p) {
    if (p == NULL) return;
    token_free(&p->currentToken);

    while (p->scopeTop != NULL) {
        scopePop(p);
    }

    if (p->funcTable) {
        htab_free(p->funcTable);
        p->funcTable = NULL;
    }

    if (p->globalVars) {
        htab_free(p->globalVars);
        p->globalVars = NULL;
    }

    astFree(p->root);
    p->root = NULL;

    freeSymbolTable(p);

    p->error = NO_ERROR;
    p->allowIs = false;
    p->sawMain = false;

    scanner_deinit();
}

error_code parse(Parser *p) {
    if (p == NULL) return INTERNAL_ERROR;

    if (updateToken(p) != NO_ERROR) return p->error;

    parseProlog(p);
    if (p->error) return p->error;

    scopePush(p);
    if (p->error) return p->error;

    // FÁZA 1: Parsovanie deklarácií (bez akejkoľvek semantickej kontroly)
    parseClass(p);
    if (p->error) return p->error;

    while (currentType(p) == TOKEN_EOL) updateToken(p);
    if (currentType(p) != TOKEN_EOF) {
        return SYNTACTIC_ERROR;
    }

    scopePop(p);

    // FÁZA 2: Kompletná semantická analýza (až po naplnení celej symbol table)
    printf("=== Starting Comprehensive Semantic Analysis ===\n");
    
    // Kontrola existencie main funkcie
    if (!p->sawMain) {
        printf("SEMANTIC: Missing static main() function\n");
        return SEM_UNDEFINED_ERROR;
    }

    // Kontrola všetkých volaní funkcií
    SemanticError semResult = check_all_function_calls(p);
    if (semResult != SEM_CHECK_OK) {
        return STATIC_SEM_PARAM_ERROR;
    }

    return NO_ERROR;
}

void printSymbolTable(Parser *p) {
    printf("=== SYMBOL TABLE ===\n");
    printf("Total symbols: %d\n\n", p->symbolTable.count);
    
    Symbol *current = p->symbolTable.symbols;
    int index = 1;
    
    while (current != NULL) {
        if (current == NULL) break;
        const char *typeStr = "UNKNOWN";
        switch (current->symType) {
            case SYM_VARIABLE: typeStr = "VARIABLE"; break;
            case SYM_FUNCTION: typeStr = "FUNCTION"; break;
            case SYM_PARAMETER: typeStr = "PARAMETER"; break;
            case SYM_BUILTIN: typeStr = "BUILTIN"; break;
            case SYM_GETTER: typeStr = "GETTER"; break;
            case SYM_SETTER: typeStr = "SETTER"; break;
            default: typeStr = "UNKNOWN"; break;
        }
        
        const char *dataTypeStr = "UNKNOWN";
        switch (current->dataType) {
            case TYPE_NUM: dataTypeStr = "NUM"; break;
            case TYPE_STRING: dataTypeStr = "STRING"; break;
            case TYPE_NULL: dataTypeStr = "NULL"; break;
            case TYPE_BOOL: dataTypeStr = "BOOL"; break;
            case TYPE_DYNAMIC: dataTypeStr = "DYNAMIC"; break;
            case TYPE_UNKNOWN: dataTypeStr = "UNKNOWN"; break;
            default: dataTypeStr = "UNKNOWN"; break;
        }
        
        const char *scopeStr = current->isGlobal ? "GLOBAL" : "LOCAL";
        const char *staticStr = current->isStatic ? "STATIC" : "INSTANCE";
        
        printf("%d. Name: %s\n", index, current->name);
        printf("   Type: %s\n", typeStr);
        printf("   Data Type: %s\n", dataTypeStr);
        printf("   Scope: %s\n", scopeStr);
        printf("   Modifier: %s\n", staticStr);
        
        // VÝPIS POČTU PARAMETROV PRE FUNKCIE A BUILT-IN
        if (current->symType == SYM_FUNCTION || current->symType == SYM_BUILTIN || 
            current->symType == SYM_SETTER) {
            printf("   Param Count: %d\n", current->paramCount);
        }
        
        printf("   --------------------\n");
        
        current = current->next;
        index++;
    }
    
    if (p->symbolTable.count == 0) {
        printf("No symbols found in the table.\n");
    }
    printf("\n");
}
