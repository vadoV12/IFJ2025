// - - - ---------------- parser.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language
// Author: Ondrej Rohár (xroharo00)
//

#include "parser.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

static Ast *parseFunction (Parser *p);
static Ast *parseStatement (Parser *p);
static Ast *parseExpression (Parser *p);
static Ast *parseBlock (Parser *p);
static Ast *parsePrimary(Parser *p);

static error_code updateToken (Parser *p) {
    token_free(&p->currentToken);
    error_code status = scanner_next(&p->currentToken);
    if (status != NO_ERROR) {
        p->error = status;
    }
    return status;
}

static TokenType currentType (Parser *p) {
    return p->currentToken.type;
}

static bool accept (Parser *p, TokenType type) {
    if (p->error != NO_ERROR) {
        //fprintf(stderr, "DEBUG: accept - already in error state\n");
        return false;
    }

    //fprintf(stderr, "DEBUG: accept - expecting: %d, got: %d\n", type, currentType(p));
    //printCurrentToken(p);

    if (currentType(p) != type) {
        //fprintf(stderr, "DEBUG: accept - token mismatch\n");
        return false;
    }

    error_code status = updateToken(p);
    if (status != NO_ERROR) {
       // fprintf(stderr, "DEBUG: accept - updateToken failed: %d\n", status);
        return false;
    }
    return true;
}

static void expect (Parser *p, TokenType type) {
    //fprintf(stderr, "DEBUG: expect - requiring token: %d\n", type);
    if(!accept(p, type) && p->error == NO_ERROR) {
       // fprintf(stderr, "DEBUG: expect - setting syntactic error\n");
        p->error = SYNTACTIC_ERROR;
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
        return false;
    }
    if (htab_find(p->scopeTop->locals, name) != NULL) {
        return false;  // už existuje v aktuálnom scope
    }
    (void)htab_lookup_add(p->scopeTop->locals, name);
    return true;
}

static bool scopeHasLocal (Parser *p, const char *name) {
    return p->scopeTop != NULL && htab_find(p->scopeTop->locals, name) != NULL;
}

static bool scopeFindAny (Parser *p, const char *name) {
    for (Scope *s = p->scopeTop; s != NULL; s = s->parent) {
        if (htab_find(s->locals, name) != NULL) {
            return true;
        }
    }
    return false;
}

static bool globalAddVar (Parser *p, const char *name) {
    if (htab_find(p->globalVars, name) != NULL) {
        return false;  // už existuje globálna premenná
    }
    (void)htab_lookup_add(p->globalVars, name);
    return true;
}

static bool globalHasVar (Parser *p, const char *name) {
    return htab_find(p->globalVars, name) != NULL;
}

static bool funcAdd (Parser *p, const char *name) {
    if (htab_find(p->funcTable, name) != NULL) {
        return false;  // už existuje funkcia
    }
    (void)htab_lookup_add(p->funcTable, name);
    return true;
}

static bool funcHas (Parser *p, const char *name) {
    return htab_find(p->funcTable, name) != NULL;
}

static void parseProlog (Parser *p) {
    expect(p, TOKEN_KW_IMPORT);
    if (p->error) return;
    
    if (currentType(p) != TOKEN_STRING || p->currentToken.content.str_val == NULL || strcmp(p->currentToken.content.str_val, "ifj25") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }

    updateToken(p);

    expect(p, TOKEN_KW_FOR);
    if (p->error) return;

    expect(p, TOKEN_KW_IFJ);  
    if (p->error) return;
    
    expect(p, TOKEN_EOL);
}

static void parseClass (Parser *p) {
    expect(p, TOKEN_KW_CLASS);
    if (p->error) return;

    if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL || strcmp(p->currentToken.content.ident, "Program") != 0 ) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    updateToken(p);

    expect(p, TOKEN_LBRACE);
    if (p->error) return;

    // PRESKOČ PRÁZNE RIADKY PO {
    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    if (p->root == NULL) {
        p->root = astProgram();
    }

    while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
        if (currentType(p) == TOKEN_EOL) {
            updateToken(p);
            continue;
        }
        Ast *func = parseFunction(p);
        if (p->error) return;
        if (astListAppend(&p->root->ast.program.functions, func) == NULL) {
            p->error = INTERNAL_ERROR;
            astFree(func);  // DÔLEŽITÉ: uvoľniť func keď append zlyhal
            return;
        }        
        // PRESKOČ PRÁZNE RIADKY MEDZI FUNKCIAMI
        while (currentType(p) == TOKEN_EOL) {
            updateToken(p);
        }
    }

    expect(p, TOKEN_RBRACE);
}

static Ast *parseBlock (Parser *p) {
    expect(p, TOKEN_LBRACE);
    if (p->error) return NULL;

    scopePush(p);
    if (p->error) return NULL;

    // PRESKOČ PRÁZNE RIADKY (voliteľné)
    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    Ast *block = astBlock();
    while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
        Ast *statement = parseStatement(p);  // Tento už rieši EOL na konci
        if (p->error){
            astFree(block);
            scopePop(p);
            return NULL;
        }
        if (statement != NULL) {
            if(astListAppend(&block->ast.block.statements, statement) == NULL){
                p->error = INTERNAL_ERROR;
                astFree(statement);
                astFree(block);
                scopePop(p);
                return NULL;
            }
        }
        
        // PRESKOČ PRÁZNE RIADKY MEDZI PRÍKAZMI
        while (currentType(p) == TOKEN_EOL) {
            updateToken(p);
        }
    }

    expect(p, TOKEN_RBRACE);
    if (p->error) {
        astFree(block);
        scopePop(p);
        return NULL;
    }

    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }
    
    scopePop(p);
    return block;
}

static Ast *parseFunction (Parser *p) {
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

    if (currentType(p) == TOKEN_ID) {
        // PARAMETRE MÔŽU BYŤ LEN LOKÁLNE PREMENNÉ
        if (!p->currentToken.content.ident) {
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
        paramCount++;
        updateToken(p);

        while (accept(p, TOKEN_COMMA)) {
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
            paramCount++;
            updateToken(p);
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
    
    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    return func;
}

static Ast *parseStatement (Parser *p) {
   // fprintf(stderr, "DEBUG: parseStatement - current token: %d\n", currentType(p));

    switch (currentType(p)) {
        case TOKEN_KW_VAR: {
            updateToken(p);
            // DEKLARÁCIA PREMENNEJ - LEN LOKÁLNA (TOKEN_ID)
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

            //htab_lookup_add(p->symTable, varName);

            if (accept(p, TOKEN_ASSIGN)) {
                Ast *expr = parseExpression(p);
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(varName);
                    astFree(expr);
                    return NULL;
                }
                return astStAssign(varName, expr);
            } else {
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(varName);
                    return NULL;
                }
                return astStVar(varName);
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
            expect(p, TOKEN_EOL);
            if (p->error) {
                astFree(condition);
                astFree(ifBlock);
                astFree(elseBlock);
                return NULL;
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
            expect(p, TOKEN_EOL);
            if (p->error) {
                astFree(condition);
                astFree(body);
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
        case TOKEN_ID:  // LOKÁLNA PREMENNÁ/FUNKCIA
        case TOKEN_GID: { // GLOBÁLNA PREMENNÁ/FUNKCIA
            bool isGid = (currentType(p) == TOKEN_GID);
            if (!p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            // NAJPRV skontroluj či nasleduje LPAREN pre volanie funkcie
            if (currentType(p) == TOKEN_LPAREN) {
                updateToken(p);  // Accept LPAREN
                // Volanie funkcie - MÔŽE BYŤ LOKÁLNA ALEBO GLOBÁLNA
                AstList *args = NULL;
                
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

                    while (accept(p, TOKEN_COMMA)) {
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
                    }
                }

                expect(p, TOKEN_RPAREN);
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                
                Ast *funcCall = astExFuncCall(name, isGid, args);
                return astStEx(funcCall);
            }
            // POTOM skontroluj ASSIGN pre priradenie
            else if (accept(p, TOKEN_ASSIGN)) {
                // Priradenie premennej - MÔŽE BYŤ LOKÁLNA ALEBO GLOBÁLNA
                if (isGid) {
                    if (!globalHasVar(p, name)) {
                        globalAddVar(p, name);
                    }
                } else {
                    if (!scopeFindAny(p, name)) {
                        p->error = SEM_UNDEFINED_ERROR;
                        free(name);
                        return NULL;
                    }
                }
                Ast *expr = parseExpression(p);
                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    astFree(expr);
                    return NULL;
                }
                return astStAssign(name, expr);
            } else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
        }
        case TOKEN_KW_IFJ: {
            updateToken(p);
            if (!accept(p, TOKEN_DOT)) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *method = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            if (!accept(p, TOKEN_LPAREN)) {
                free(method);
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            AstList *args = NULL;
            if (currentType(p) != TOKEN_RPAREN) {
                Ast *argument = parseExpression(p);
                if (p->error) {
                    free(method);
                    astFree(argument);
                    return NULL;
                }
                if (astListAppend(&args, argument) == NULL) {
                    free(method);
                    astFree(argument);
                    p->error = INTERNAL_ERROR;
                    return NULL;
                }
                while (accept(p, TOKEN_COMMA)) {
                    Ast *nextArgument = parseExpression(p);
                    if (p->error) {
                        free(method);
                        astFreeList(args);
                        return NULL;
                    }
                    if (astListAppend(&args, nextArgument) == NULL) {
                        free(method);
                        astFree(nextArgument);
                        astFreeList(args);
                        p->error = INTERNAL_ERROR;
                        return NULL;
                    }
                }
            }

            if (!accept(p, TOKEN_RPAREN)) {
                free(method);
                astFreeList(args);
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            expect(p, TOKEN_EOL);
            if (p->error) {
                free(method);
                astFreeList(args);
                return NULL;
            }

            const char *prefix = "Ifj.";
            size_t fullNameLen = strlen(prefix) + strlen(method) + 1;
            char *fullName = (char *)malloc(fullNameLen);
            if (fullName == NULL) {
                free(method);
                astFreeList(args);
                p->error = INTERNAL_ERROR;
                return NULL;
            }
            memcpy(fullName, prefix, strlen(prefix));
            memcpy(fullName + strlen(prefix), method, strlen(method) + 1);
            free(method);

            Ast *funcCall = astExFuncCall(fullName, true, args);
            return astStEx(funcCall);
        }
        default: 
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}

// --------------------------- EXPRESSION -------------------------------

static inline bool isExprEnd (TokenType t) {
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

static inline bool isBinOp (Parser *p, TokenType t) {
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
        //case TOKEN_ASSIGN:
            return true;
        case TOKEN_KW_IS:
            return p->allowIs;
        default:
            return false;
    }
}

static int opPrecedence (TokenType t) {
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
        //case TOKEN_ASSIGN:
	    	//return 1; // right associative
        default:
            return -1;
    }
}

//static inline bool isRightAssociative (TokenType t) {
//		return (t == TOKEN_ASSIGN);}

static Ast *parsePrimary (Parser *p) {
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

        case TOKEN_ID:   // LOKÁLNA PREMENNÁ/FUNKCIA
        case TOKEN_GID: { // GLOBÁLNA PREMENNÁ/FUNKCIA
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            bool isGid = (currentType(p) == TOKEN_GID);
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            if (accept(p, TOKEN_LPAREN)) {
                // VOLANIE FUNKCIE - MÔŽE BYŤ LOKÁLNA ALEBO GLOBÁLNA
                AstList *args = NULL;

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

                    while (accept(p, TOKEN_COMMA)) {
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
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                /*
                if (!funcHas(p, name)) {
                    p->error = SEM_UNDEFINED_ERROR;
                    free(name);
                    astFreeList(args);
                    return NULL;
                }
                */
                return astExFuncCall(name, isGid, args);
            }
            // PREMENNÁ V EXPRESII - MÔŽE BYŤ LOKÁLNA ALEBO GLOBÁLNA
            if (isGid) {
                if (!globalHasVar(p, name)) {
                    globalAddVar(p, name);
                }
                return astExGid(name);
            } else {
                if (!scopeFindAny(p, name)) {
                    p->error = SEM_UNDEFINED_ERROR;
                    free(name);
                    return NULL;
                }
                return astExId(name);
            }
        }
        case TOKEN_KW_IFJ: {
            updateToken(p);
            if (!accept(p, TOKEN_DOT)) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *method = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            size_t prefixLen = strlen("Ifj.");
            size_t methodLen = strlen(method);
            char *fullName = (char *)malloc(prefixLen + methodLen + 1);
            if (fullName == NULL) {
                fprintf(stderr, "Internal error: memory allocation failed\n");
                exit(INTERNAL_ERROR);
            }
            memcpy(fullName, "Ifj.", prefixLen);
            memcpy(fullName + prefixLen, method, methodLen + 1);
            free(method);

            if (!accept(p, TOKEN_LPAREN)) {
                free(fullName);
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            AstList *args = NULL;
            if (currentType(p) != TOKEN_RPAREN) {
                Ast *argument = parseExpression(p);
                if (p->error) {
                    free(fullName);
                    astFree(argument);
                    return NULL;
                }
                if (astListAppend(&args, argument) == NULL) {
                    free(fullName);
                    astFree(argument);
                    p->error = INTERNAL_ERROR;
                    return NULL;
                }
                while (accept(p, TOKEN_COMMA)) {
                    Ast *nextArgument = parseExpression(p);
                    if (p->error) {
                        free(fullName);
                        astFreeList(args);
                        return NULL;
                    }
                    if (astListAppend(&args, nextArgument) == NULL) {
                        free(fullName);
                        astFree(nextArgument);
                        astFreeList(args);
                        p->error = INTERNAL_ERROR;
                        return NULL;
                    }
                }
            }

            if (!accept(p, TOKEN_RPAREN)) {
                free(fullName);
                astFreeList(args);
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            return astExFuncCall(fullName, false, args);
        }
        default:
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}

typedef struct {
    Ast **items;
    int size;
    int capacity;
} AstStack;

static void astStackInit (AstStack *s) {
    s->items = NULL;
    s->size = 0;
    s->capacity = 0;
}

static void astStackFree (AstStack *s) {
    if (s->items) {
        free(s->items);
        s->items = NULL;
    }
    s->size = 0;
    s->capacity = 0;
}

static void astStackPush (AstStack *s, Ast *new) {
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

static Ast *astStackPop (AstStack *s) {
    if (s->size == 0) {
        return NULL;
    }
    return s->items[--s->size];
}


typedef struct {
    TokenType *items;
    int size;
    int capacity;
} OpStack;

static void opStackInit (OpStack *s) {
    s->items = NULL;
    s->size = 0;
    s->capacity = 0;
}

static void opStackFree (OpStack *s) {
    if (s->items) {
        free(s->items);
        s->items = NULL;
    }
    s->size = 0;
    s->capacity = 0;
}

static void opStackPush (OpStack *s, TokenType t) {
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


static TokenType opStackPop (OpStack *s) {
    if (s->size == 0) {
        return TOKEN_INVALID;
    }
    return s->items[--s->size];
}

static TokenType opStackTop (OpStack *s) {
    return (s->size ? s->items[s->size - 1] : TOKEN_INVALID);
}

static bool reduceOnce (Parser *p, AstStack *values, OpStack *ops) {
    TokenType op = opStackPop(ops);
    Ast *rhs = astStackPop(values);
    Ast *lhs = astStackPop(values);
    if (op == TOKEN_INVALID || rhs == NULL || lhs == NULL) {
        p->error = SYNTACTIC_ERROR;
        if (rhs) astFree(rhs);
        if (lhs) astFree(lhs);
        return false;
    }
    Ast *newNode = astExBinop(op, lhs, rhs);
    astStackPush(values, newNode);
    return true;
}

static Ast *parseTypeLiteral (Parser *p) {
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


static Ast *parseExpression (Parser *p) {
    AstStack values;
    astStackInit(&values);
    OpStack ops;
    opStackInit(&ops);

    Ast *first = parsePrimary(p);
    if (p->error) {
        astStackFree(&values);
        opStackFree(&ops);
        return NULL;
    }
    astStackPush(&values, first);

    for (;;) {
        TokenType t = currentType(p);
        if (isExprEnd(t)) {
            break;
        }
        if (!isBinOp(p, t)) break;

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
        p->error = SYNTACTIC_ERROR;
        for (int i = 0; i < values.size; i++) {
            astFree(values.items[i]);
        }
        astStackFree(&values);
        opStackFree(&ops);
        return NULL;
    }

    Ast *result = astStackPop(&values);
    astStackFree(&values);
    opStackFree(&ops);
    return result;
}

// ---------------------------------------------------------------------

void parserInit (Parser *p) {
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

    scanner_init(stdin);
}

void parserFree (Parser *p) {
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

    scanner_deinit();
}

error_code parse (Parser *p) {
    if (p == NULL) return INTERNAL_ERROR;

    if (updateToken(p) != NO_ERROR) return p->error;

    parseProlog(p);
    if (p->error) return p->error;

    scopePush(p);
    if (p->error) return p->error;

    parseClass(p);
    if (p->error) return p->error;

    while (currentType(p) == TOKEN_EOL) updateToken(p);
    if (currentType(p) != TOKEN_EOF) {
        return SYNTACTIC_ERROR;
    }

    scopePop(p);

    if (!p->sawMain) {
        return SEM_UNDEFINED_ERROR;
    }

    // debug:
	// astPrint(p->root, 0);

    return NO_ERROR;
}