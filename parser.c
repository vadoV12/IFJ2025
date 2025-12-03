/**
* @file parser.c
* @brief Syntakticky analyzator jazyka IFJ25.
*
* @author Ondrej Rohar (xroharo00)
*/

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "parser.h"
#include "ast.h"
#include "semantic.h"
#include "utils.h"

/**
* @brief Reprezentuje scope pre lokalne premenne
* 
* Scope tvori jednosmerne viazany zoznam lexikalnych ramcov.
* Kazdy scope obsahuje hash tabulku lokalnych premennych a ukazovatel na rodicovsky scope.
*/
struct Scope {
    htab_t *locals;
    struct Scope *parent;
};

// - - - - - - deklaracia funkcii - - - - - -

static void initBuiltinFunctions(Parser *p);
static void initSymbolTable(Parser *p);
static void freeSymbolTable(Parser *p);

static bool addSymbol(Parser *p, const char *name, SymbolType symType, DataType dataType, bool isGlobal, bool isStatic, int paramCount,
                      Ast *definition);

static error_code updateToken(Parser *p);
static TokenType currentType(Parser *p);

static bool accept(Parser *p, TokenType type);
static void expect(Parser *p, TokenType type);

static void scopePush(Parser *p);
static void scopePop(Parser *p);
static bool scopeAddLocal(Parser *p, const char *name);
static bool scopeFindAny(Parser *p, const char *name);

static bool globalAddVar(Parser *p, const char *name);
static bool globalHasVar(Parser *p, const char *name);

static bool funcAdd(Parser *p, const char *name, int paramCount);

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

// - - - - - - definicia funkcii - - - - - -

/**
* @brief Inicializuje zabudovane funkcie v tabulke symbolov
* 
* Do globalnej tabulky symbolov symbolTable prida zabudovane funkcie jazyka IFJ25.
* Eviduje ich nazvy, typy navratovych hodnot a pocet parametrov.
*
* @param p Ukazovatel na strukturu Parser
*/
static void initBuiltinFunctions(Parser *p) {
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

    funcAdd(p, "Ifj.read_str", 0);
    funcAdd(p, "Ifj.read_num", 0);
    funcAdd(p, "Ifj.write", 1);
    funcAdd(p, "Ifj.floor", 1);
    funcAdd(p, "Ifj.str", 1);
    funcAdd(p, "Ifj.length", 1);
    funcAdd(p, "Ifj.substring", 3);
    funcAdd(p, "Ifj.strcmp", 2);
    funcAdd(p, "Ifj.ord", 2);
    funcAdd(p, "Ifj.chr", 1);

    funcAdd(p, "write", 1);
    funcAdd(p, "read_str", 0);
    funcAdd(p, "read_num", 0);
    funcAdd(p, "floor", 1);
    funcAdd(p, "str", 1);
    funcAdd(p, "length", 1);
    funcAdd(p, "substring", 3);
    funcAdd(p, "strcmp", 2);
    funcAdd(p, "ord", 2);
    funcAdd(p, "chr", 1);
}

/** 
* @brief Inicializuje prazdnu tabulku symbolov
*
* @param p Ukazovatel na strukturu Parser
*/
static void initSymbolTable(Parser *p) {
    p->symbolTable.symbols = NULL;
    p->symbolTable.count = 0;
}

/**
* @brief Uvolni pamat obsadenu tabulkou symbolov
*
* @param p Ukazovatel na strukturu Parser
*/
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

/**
* @brief Vytvori kluc pre funkciu na zaklade nazvu, poctu parametrov a typu symbolu
* 
* @param name Nazov funkcie bez prefixu
* @param paramCount Pocet parametrov funkcie
* @param symType Typ symbolu (funkcia, getter, setter, builtin)
* @return Dynamicky alokovany retazec reprezentujuci kluc funkcie, alebo NULL pri chybe alokacie
*/
static char *make_function_key_typed(const char *name, int paramCount, SymbolType symType) {
    char *key;
    const char *prefix = "";

    switch (symType) {
        case SYM_GETTER:
            prefix = "getter:";
            break;
        case SYM_SETTER:
            prefix = "setter:";
            break;
        case SYM_FUNCTION:
        case SYM_BUILTIN:
            prefix = "func:";
            break;
        default:
            prefix = "unknown:";
    }

    if (func_asprintf(&key, "%s%s#%d", prefix, name, paramCount) == -1) {
        return NULL;
    }
    return key;
}

/**
* @brief Prida funkciu, getter, setter alebo builtin do tabulky funkcii
*
* Skontroluje, ci funkcia s danym nazvom a poctom parametrov uz neexistuje.
* Ak neexistuje, vytvori kluc a prida ho do hash tabulky funkcii.
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov funkcie
* @param paramCount Pocet parametrov funkcie
* @param symType Typ symbolu (funkcia, getter, setter, builtin)
* @return true, ak bola funkcia uspesne pridana, false ak uz existuje alebo pri chybe
*/
static bool funcAddTyped(Parser *p, const char *name, int paramCount, SymbolType symType) {
    char *key = make_function_key_typed(name, paramCount, symType);
    if (!key) {
        p->error = INTERNAL_ERROR;
        return false;
    }

    if (htab_find(p->funcTable, key) != NULL) {
        free(key);
        return false;
    }

    (void)htab_lookup_add(p->funcTable, key);
    free(key);
    return true;
}

/**
* @brief Prida beznu funkciu do tabulky funkcii parsera
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov funkcie
* @param paramCount Pocet parametrov funkcie
* @return true, ak bola funkcia uspesne pridana, false ak uz existuje alebo pri chybe
*/
static bool funcAdd(Parser *p, const char *name, int paramCount) {
    return funcAddTyped(p, name, paramCount, SYM_FUNCTION);
}

/**
* @brief Prida novy symbol do tabulky symbolov parsera
*
* Obsluhuje pridavanie roznych typov symbolov (funkcie, premenne, parametre, gettery, settery, builtin) a kontroluje konflikty.
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov symbolu
* @param symType Typ symbolu (funkcia, premenna, parameter, getter, setter, builtin)
* @param dataType Datovy typ symbolu
* @param isGlobal True, ak je symbol globalny, inak false
* @param isStatic True, ak je funkcia staticka, inak false
* @param paramCount Pocet parametrov funkcie (pre funkcie, gettery, settery)
* @param definition Ukazovatel na AST uzol reprezentujuci definiciu symbolu
* @return true, ak bol symbol uspesne pridany, inak false
*/
static bool addSymbol(Parser *p, const char *name, SymbolType symType, DataType dataType, bool isGlobal, bool isStatic, int paramCount,
                      Ast *definition) {
    if (symType == SYM_FUNCTION || symType == SYM_BUILTIN || symType == SYM_GETTER || symType == SYM_SETTER) {
        Symbol *existing = p->symbolTable.symbols;
        while (existing != NULL) {
            if (strcmp(existing->name, name) == 0) {
                // dva gettery = konflikt
                if (symType == SYM_GETTER && existing->symType == SYM_GETTER) {
                    p->error = SEM_REDEF_ERROR;
                    return false;
                }
                // dva settery = konflikt
                if (symType == SYM_SETTER && existing->symType == SYM_SETTER) {
                    p->error = SEM_REDEF_ERROR;
                    return false;
                }
            }
            existing = existing->next;
        }
    }

    Symbol *newSym = (Symbol *)calloc(1, sizeof(Symbol));
    if (newSym == NULL) {
        p->error = INTERNAL_ERROR;
        return false;
    }

    newSym->name = func_strdup(name);
    if (newSym->name == NULL) {
        free(newSym);
        p->error = INTERNAL_ERROR;
        return false;
    }
    newSym->symType = symType;
    newSym->dataType = dataType;
    newSym->isGlobal = isGlobal;
    newSym->isStatic = isStatic;
    newSym->paramCount = paramCount;

    if (isGlobal) {
        newSym->depth = 0;
    } else {
        if (symType == SYM_PARAMETER) {
            newSym->depth = p->functionDepth;
        } else {
            newSym->depth = p->varDepth;
        }
        newSym->functionDepth = p->functionDepth;
    }

    newSym->definition = definition;
    newSym->next = p->symbolTable.symbols;
    p->symbolTable.symbols = newSym;
    p->symbolTable.count++;
    /*
           (symType == SYM_GETTER ? "getter" :
            symType == SYM_SETTER ? "setter" :
            symType == SYM_BUILTIN ? "builtin" : "function"),
           name, paramCount);*/
    return true;
}

/**
* @brief Nacita nasledujuci token zo scannera a aktualizuje currentToken v parseri
*
* Uvolni predosly token a ziska novy token zo scannera
* Pri chybe nastavi p->error
*
* @param p Ukazovatel na strukturu Parserr
* @return Chybovy kod z enumeracie ::error_code
*/
static error_code updateToken(Parser *p) {
    token_free(&p->currentToken);
    error_code status = scanner_next(&p->currentToken);

    // printf("TOKEN: %d", p->currentToken.type);
    /*
    if (p->currentToken.type == TOKEN_ID || p->currentToken.type == TOKEN_GID) {
        printf(" ('%s')", p->currentToken.content.ident ? p->currentToken.content.ident : "NULL");
    }*/
    // printf("\n");
    // fflush(stdout);

    if (status != NO_ERROR) {
        // fflush(stdout);
        p->error = status;
    }
    return status;
}

/**
* @brief Ziska typ aktualneho tokenu v parseri
*
* @param p Ukazovatel na strukturu Parser
* @return Hodnota z enumeracie ::TokenType reprezentujuca typ aktualneho tokenu
*/
static TokenType currentType(Parser *p) {
    return p->currentToken.type;
}

/**
* @brief Pokusi sa akceptovat token daneho typu
*
* Ak je aktualny token daneho typu, posunie sa na dalsi token a vrati true.
* Ak nie je, vrati false a nezmeni stav parsera. Pri chybe zo scanneru nastavi p->error.
*
* @param p Ukazovatel na strukturu Parser
* @param type Ocakavany typ tokenu
* @return true, ak bol token akceptovany, inak false
*/
static bool accept(Parser *p, TokenType type) {
    if (p->error != NO_ERROR) {
        return false;
    }

    if (currentType(p) != type) {
        return false;
    }

    error_code status = updateToken(p);

    if (status != NO_ERROR) {
        return false;
    }

    return true;
}

/**
* @brief Ocakava token daneho typu, inak nastavi syntakticku chybu
*
* Vola accept() a ak token nie je akceptovaný, nastaví p->error na SYNTACTIC_ERROR.
*
* @param p Ukazovatel na strukturu Parser
* @param type Ocakavany typ tokenu
*/
static void expect(Parser *p, TokenType type) {
    if (!accept(p, type)) {
        if (p->error == NO_ERROR) {
            p->error = SYNTACTIC_ERROR;
        } else {
        }
    } else {
    }
}

/**
* @brief Vytvori novy ramec a nastavi ho ako aktualny v parseri
*
* Alokuje novu strukturu ::Scope, inicializuje hash tabulku a vlozi ju na vrchol zasobnika ramcov v parseri.
* Zaroven zvysi hodnoty scopeDepth a varDepth.
*
* @param p Ukazovatel na strukturu Parser
*/
static void scopePush(Parser *p) {
    Scope *newScope = (Scope *)calloc(1, sizeof(Scope));
    if (newScope == NULL) {
        p->error = INTERNAL_ERROR;
        return;
    }
    newScope->locals = htab_init(1000);
    if (newScope->locals == NULL) {
        free(newScope);
        p->error = INTERNAL_ERROR;
        return;
    }
    newScope->parent = p->scopeTop;
    p->scopeTop = newScope;

    p->scopeDepth++;
    p->varDepth++;
}

/**
* @brief Odstrani vrchny ramec zo zasobnika ramcov
*
* Uvolni hash tabulku a strukturu ::Scope na vrchole zasobnika ramcov, posunie ukazovatel
* na rodicovsky ramec a zmensi hodnoty scopeDepth a varDepth.
*
* @param p Ukazovatel na strukturu Parser
*/
static void scopePop(Parser *p) {
    if (p->scopeTop == NULL) {
        return;
    }
    Scope *s = p->scopeTop;
    p->scopeTop = s->parent;
    htab_free(s->locals);
    free(s);

    if (p->scopeDepth > 0) {
        p->scopeDepth--;
    }

    if (p->varDepth > 0) {
        p->varDepth--;
    }
}

/**
* @brief Prida lokalnu premennu do aktualneho ramca
*
* Skontroluje, ci aktualny ramec existuje a ci lokalna premmenna s danym menom v ramci uz neexistuje
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov lokalnej premennej
* @return true, ak bola lokalna premmenna uspesne pridana, inak false
*/
static bool scopeAddLocal(Parser *p, const char *name) {
    if (p->scopeTop == NULL) {
        return false;
    }
    if (htab_find(p->scopeTop->locals, name) != NULL) {
        return false;
    }
    (void)htab_lookup_add(p->scopeTop->locals, name);
    return true;
}

/**
* @brief Hlada lokalnu premennu v aktualnom a rodicovskych ramcoch
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov lokalnej premennej
* @return true, ak bola lokalna premmenna najdena, inak false
*/
static bool scopeFindAny(Parser *p, const char *name) {
    for (Scope *s = p->scopeTop; s != NULL; s = s->parent) {
        if (htab_find(s->locals, name) != NULL) {
            return true;
        }
    }
    return false;
}

/**
* @brief Prida globalnu premennu do tabulky globalnych premennych
* 
* @param p Ukazovatel na strukturu Parser
* @param name Nazov globalnej premennej
* @return true, ak bola globalna premmenna uspesne pridana, inak false
*/
static bool globalAddVar(Parser *p, const char *name) {
    if (htab_find(p->globalVars, name) != NULL) {
        return false;
    }

    htab_pair_t *result = htab_lookup_add(p->globalVars, name);
    if (result == NULL) {
        return false;
    }

    return true;
}

/**
* @brief Zisti ci globalna premmenna existuje v tabulke globalnych premennych
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov globalnej premennej
* @return true, ak globalna premmenna existuje, inak false
*/
static bool globalHasVar(Parser *p, const char *name) {
    return htab_find(p->globalVars, name) != NULL;
}

/**
* @brief Syntakticky analyzuje uvodny prolog zdrojoveho kodu
*
* Ocakava nasledujucu strukturu:
* @code
* import "ifj25" for Ifj
* @endcode
*
* Pri chybe nastavi p->error na SYNTACTIC_ERROR
* 
* @param p Ukazovatel na strukturu Parser
*/
static void parseProlog(Parser *p) {
    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    expect(p, TOKEN_KW_IMPORT);
    if (p->error) return;

    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    if (currentType(p) != TOKEN_STRING || strcmp(p->currentToken.content.str_val, "ifj25") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    updateToken(p);

    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    expect(p, TOKEN_KW_FOR);
    if (p->error) return;

    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    expect(p, TOKEN_KW_IFJ);
    if (p->error) return;

    expect(p, TOKEN_EOL);
}

/**
* @brief Syntakticky analyzuje definiciu hlavnej triedy Program a jej telo
*
* Ocakava nasledujucu strukturu:
* @code
* class Program {
*     static ...
* }
* @endcode
*
* V tele triedy vyhladava funkcie, settery a gettery a pridava ich do AST.
* Pri chybe nastavi p->error na SYNTACTIC_ERROR
*
* @param p Ukazovatel na strukturu Parser
*/
static void parseClass(Parser *p) {
    
    while(currentType(p) == TOKEN_EOL){
        updateToken(p);
    }

    expect(p, TOKEN_KW_CLASS);
    if (p->error) return;

    if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL || strcmp(p->currentToken.content.ident, "Program") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    updateToken(p);

    expect(p, TOKEN_LBRACE);
    if (p->error) return;

    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    if (p->root == NULL) {
        p->root = astProgram();
    }

    

    // int funcCount = 0;
    while (currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF && p->error == NO_ERROR) {
        if (currentType(p) == TOKEN_EOL) {
            updateToken(p);
            continue;
        }

        

        Ast *func = parseFunction(p);
        if (p->error) {
            
            return;
        }

        if (astListAppend(&p->root->ast.program.functions, func) == NULL) {
            p->error = INTERNAL_ERROR;
            astFree(func);
            return;
        }

        while (currentType(p) == TOKEN_EOL) {
            updateToken(p);
        }
    }

    

    expect(p, TOKEN_RBRACE);

    
}

/**
* @brief Syntakticky analyzuje blok kodu ohraniceny zlozenymi zatvorkami
*
* Vytvori novy ramec, analyzuje vnutorne vyrazy po '}' alebo EOF a vytvara AST uzol bloku
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci blok, alebo NULL pri chybe
*/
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
        Ast *statement = parseStatement(p);

        if (p->error) {
            scopePop(p);
            return NULL;
        }

        if (statement != NULL) {
            if (astListAppend(&block->ast.block.statements, statement) == NULL) {
                p->error = INTERNAL_ERROR;
                scopePop(p);
                return NULL;
            }
        }

        while (currentType(p) == TOKEN_EOL) {
            updateToken(p);
        }

        if (statement == NULL && currentType(p) != TOKEN_RBRACE && currentType(p) != TOKEN_EOF) {
            p->error = SYNTACTIC_ERROR;
            scopePop(p);
            return NULL;
        }
    }

    if (p->error) {
        scopePop(p);
        return NULL;
    }

    expect(p, TOKEN_RBRACE);
    if (p->error) {
        scopePop(p);
        return NULL;
    }

    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    scopePop(p);
    return block;
}

/**
* @brief Vyhlada symbol v tabulke symbolov podla mena
* 
* @param p Ukazovatel na strukturu Parser
* @param name Nazov symbolu
* @return Ukazovatel na strukturu Symbol, ak bol symbol najdeny, inak NULL
*/
static Symbol *findSymbol(Parser *p, const char *name) {
    for (Symbol *s = p->symbolTable.symbols; s != NULL; s = s->next) {
        if (s->name && strcmp(s->name, name) == 0) {
            return s;
        }
    }
    return 0;
}

/** 
* @brief Syntakticky analyzuje definiciu beznej statickej funkcie
*
* Spracuje hlavicku funkcie, zoznam parametrov, telo funkcie a vytvori AST uzol reprezentujuci funkciu.
* Registruje funkciu v tabulke symbolov a tabulke funkcii.
*
* @param p Ukazovatel na strukturu Parser
* @param isStatic True, ak je funkcia staticka, inak false
* @param funcName Nazov funkcie
* @return Ukazovatel na AST uzol reprezentujuci funkciu, alebo NULL pri chybe
*/
static Ast *parseRegularFunction(Parser *p, bool isStatic, char *funcName) {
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

    p->functionDepth++;
    int currentDepth = p->functionDepth;
    AstList *params = NULL;
    int paramCount = 0;

    if (currentType(p) != TOKEN_RPAREN) {
        if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
            p->error = SYNTACTIC_ERROR;
            free(funcName);
            scopePop(p);
            return NULL;
        }
        char *paramName = p->currentToken.content.ident;
        p->currentToken.content.ident = NULL;

        if (!scopeAddLocal(p, paramName)) {
            p->error = SEM_REDEF_ERROR;
            free(funcName);
            free(paramName);
            scopePop(p);
            astFreeList(params);
            return NULL;
        }

        Ast *paramNode = astExId(paramName, p->functionDepth);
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
            scopePop(p);
            astFreeList(params);
            return NULL;
        }
        paramCount++;
        updateToken(p);

        while (currentType(p) == TOKEN_COMMA) {
            updateToken(p);

            if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                free(funcName);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }

            char *paramNames = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;

            if (!scopeAddLocal(p, paramNames)) {
                p->error = SEM_REDEF_ERROR;
                free(funcName);
                free(paramNames);
                scopePop(p);
                astFreeList(params);
                return NULL;
            }

            Ast *newNode = astExId(paramNames, p->functionDepth);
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

    if (!addSymbol(p, funcName, SYM_FUNCTION, TYPE_DYNAMIC, false, isStatic, paramCount, NULL)) {
        free(funcName);
        scopePop(p);
        astFreeList(params);
        if (p->error == NO_ERROR) {
            p->error = SEM_REDEF_ERROR;
        }
        return NULL;
    }

    if (!funcAddTyped(p, funcName, paramCount, SYM_FUNCTION)) {
        p->error = SEM_REDEF_ERROR;
        free(funcName);
        scopePop(p);
        astFreeList(params);
        return NULL;
    }

    Ast *body = parseBlock(p);

    if (p->error) {
        p->functionDepth--;
        free(funcName);
        scopePop(p);
        astFreeList(params);
        return NULL;
    }
    p->functionDepth--;

    scopePop(p);

    Ast *func = astFunc(funcName, isStatic, currentDepth);
    func->ast.func.params = params;
    func->ast.func.body = body;

    if (isStatic && strcmp(funcName, "main") == 0 && paramCount == 0) {
        p->sawMain = true;
    }

    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->symType == SYM_FUNCTION && strcmp(current->name, funcName) == 0 && current->paramCount == paramCount) {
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

/**
* @brief Syntakticky analyzuje definiciu statickej funkcie, settera alebo gettera
*
* Vytvori AST uzol reprezentujuci funkciu, setter alebo getter.
* Volanim prislusnej funkcie vytvori AST uzol.
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci funkciu, setter alebo getter, alebo NULL pri chybe
*/
static Ast *parseFunction(Parser *p) {
    if (p->functionDepth > 0) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    if (currentType(p) != TOKEN_KW_STATIC) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    updateToken(p);
    bool isStatic = true;

    if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    char *funcName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    updateToken(p);

    if (currentType(p) == TOKEN_ASSIGN) {
        return parseSetter(p, isStatic, funcName);
    } else if (currentType(p) == TOKEN_LBRACE) {
        return parseGetter(p, isStatic, funcName);
    } else {
        return parseRegularFunction(p, isStatic, funcName);
    }
}

/**
* @brief Najde vhodnu hlbku premennej alebo parametra v tabulke symbolov
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov premennej
* @return Hlbka premennej alebo parametra, alebo 0 ak nebola najdena
*/
static int findVarDepth(Parser *p, const char *name) {
    int bestDepth = -1;

    for (Symbol *s = p->symbolTable.symbols; s != NULL; s = s->next) {
        if ((s->symType == SYM_VARIABLE || s->symType == SYM_PARAMETER) && s->name && strcmp(s->name, name) == 0 &&
            s->functionDepth == p->functionDepth) {
            if (s->symType == SYM_PARAMETER) {
                return s->depth;
            }

            if (s->depth <= p->varDepth) {
                if (bestDepth < 0 || s->depth > bestDepth) {
                    bestDepth = s->depth;
                }
            }
        }
    }

    return bestDepth >= 0 ? bestDepth : 0;
}

/**
* @brief Syntakticky analyzuje jeden prikaz v bloku kodu
*
* Spracuje bloky, deklaracie premennych, priradenia, if, while, return a volania funkcii a volania Ifj.* funkcii.
* Vytvori prislusny AST uzol reprezentujuci prikaz.
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci prikaz, alebo NULL pri chybe
*/
static Ast *parseStatement(Parser *p) {
    if (currentType(p) == TOKEN_KW_STATIC) {
        if (p->functionDepth > 0) {
            p->error = SYNTACTIC_ERROR;
            return NULL;
        }
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    switch (currentType(p)) {
        case TOKEN_LBRACE: {
            return parseBlock(p);
        }
        case TOKEN_KW_VAR: {
            updateToken(p);

            if (currentType(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *varName = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            Symbol *existing = p->symbolTable.symbols;
            while (existing != NULL) {
                if (existing->symType == SYM_PARAMETER && strcmp(existing->name, varName) == 0 && existing->depth == p->varDepth - 1) {
                    p->error = SEM_REDEF_ERROR;
                    free(varName);
                    return NULL;
                }
                existing = existing->next;
            }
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

            int depth = p->varDepth;

            if (accept(p, TOKEN_ASSIGN)) {
                Ast *expr = parseExpression(p);

                DataType inferredType = infer_type_from_expression(p, expr);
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
                    resultNode->ast.st_assign.varDepth = depth;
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
                resultNode->ast.st_var.varDepth = depth;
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
            if (currentType(p) != TOKEN_EOL && currentType(p) != TOKEN_RBRACE) {
                expr = parseExpression(p);
                if (p->error) {
                    return NULL;
                }
            }

            if (currentType(p) == TOKEN_EOL) {
                updateToken(p);
            } else if (currentType(p) != TOKEN_RBRACE) {
                p->error = SYNTACTIC_ERROR;
                astFree(expr);
                return NULL;
            }

            return astStReturn(expr);
        }

        case TOKEN_KW_IFJ: {
            updateToken(p);
            Ast *ifjCall = parseIfjCall(p);
            if (p->error) {
                return NULL;
            }
            return astStEx(ifjCall);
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
            } else if (accept(p, TOKEN_ASSIGN)) {  // ID = expr

                Symbol *setter = NULL;
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if (current->symType == SYM_SETTER && strcmp(current->name, name) == 0) {
                        setter = current;
                        break;
                    }
                    current = current->next;
                }

                if (setter != NULL) {
                    Ast *expr = parseExpression(p);
                    if (p->error) {
                        free(name);
                        astFree(expr);
                        return NULL;
                    }

                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        astFree(expr);
                        return NULL;
                    }

                    AstList *args = NULL;
                    if (astListAppend(&args, expr) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        astFree(expr);
                        return NULL;
                    }

                    Ast *setterCall = astExFuncCall(name, false, args);
                    setterCall->ast.ex_func_call.isSetter = true;
                    return astStEx(setterCall);
                }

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

                int depth = findVarDepth(p, name);
                if (depth < 0) {
                    depth = 0;
                }

                Symbol *symbolToUpdate = p->symbolTable.symbols;
                while (symbolToUpdate != NULL) {
                    if (symbolToUpdate->symType == SYM_VARIABLE && strcmp(symbolToUpdate->name, name) == 0) {
                        /*DataType newType = infer_type_from_expression(p, expr);

                        if (newType != TYPE_UNKNOWN) {
                            printf("DEBUG: Updating symbol '%s' type from %d to %d\n",
                                name, symbolToUpdate->dataType, newType);
                            symbolToUpdate->dataType = newType;
                        }*/
                        break;
                    }
                    symbolToUpdate = symbolToUpdate->next;
                }

                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                }

                Ast *assignNode = astStAssign(name, expr);
                assignNode->ast.st_assign.varDepth = depth;
                return assignNode;
            } else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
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

            if (isGid && currentType(p) == TOKEN_DOT) {
                updateToken(p);

                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }

                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);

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

                    AstList *args = NULL;
                    if (astListAppend(&args, expr) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        free(memberName);
                        astFree(expr);
                        return NULL;
                    }

                    free(name);
                    Ast *setterCall = astExFuncCall(memberName, false, args);
                    setterCall->ast.ex_func_call.isSetter = true;
                    return astStEx(setterCall);
                }

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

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

                    free(name);
                    Ast *getterCall = astExFuncCall(memberName, false, NULL);
                    getterCall->ast.ex_func_call.isSetter = true;
                    return astStEx(getterCall);
                }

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

            if (currentType(p) == TOKEN_LPAREN) {
                updateToken(p);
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
                if (isGid) {
                    Symbol *existing = p->symbolTable.symbols;
                    bool isFunction = false;
                    while (existing != NULL) {
                        if (existing->name && strcmp(existing->name, name) == 0) {
                            if (existing->symType == SYM_FUNCTION || existing->symType == SYM_GETTER || existing->symType == SYM_SETTER ||
                                existing->symType == SYM_BUILTIN) {
                                isFunction = true;
                                break;
                            }
                        }
                        existing = existing->next;
                    }

                    if (isFunction) {
                        p->error = SEM_REDEF_ERROR;
                        free(name);
                        return NULL;
                    }

                    if (!globalHasVar(p, name)) {
                        if (!globalAddVar(p, name)) {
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
                    Symbol *setter = NULL;
                    Symbol *current = p->symbolTable.symbols;
                    while (current != NULL) {
                        if (current->symType == SYM_SETTER && strcmp(current->name, name) == 0) {
                            setter = current;
                            break;
                        }
                        current = current->next;
                    }

                    if (setter == NULL && !scopeFindAny(p, name)) {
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

                int depth = 0;
                Symbol *sym = findSymbol(p, name);
                if (sym) depth = sym->depth;
                if (currentType(p) == TOKEN_EOL) {
                    updateToken(p);
                }

                Ast *assignNode = astStAssign(name, expr);
                assignNode->ast.st_assign.varDepth = depth;
                return assignNode;
            } else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
        }
        default: {
            p->error = SYNTACTIC_ERROR;
            return NULL;
        }
    }
}

/**
* @brief Syntakticky analyzuje definiciu gettera
*
* Spracuje telo gettera a vytvori AST uzol reprezentujuci getter.
* Registruje getter v tabulke symbolov a tabulke funkcii.

* @param p Ukazovatel na strukturu Parser
* @param isStatic True, ak je getter staticky, inak false
* @param name Nazov gettera
* @return Ukazovatel na AST uzol reprezentujuci getter, alebo NULL pri chybe
*/
static Ast *parseGetter(Parser *p, bool isStatic, char *name) {
    if (!funcAddTyped(p, name, 0, SYM_GETTER)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        return NULL;
    }

    scopePush(p);
    if (p->error) {
        free(name);
        return NULL;
    }

    p->functionDepth++;
    int currentDepth = p->functionDepth;
    Ast *body = parseBlock(p);

    if (p->error) {
        p->functionDepth--;
        free(name);
        scopePop(p);
        return NULL;
    }
    p->functionDepth--;

    scopePop(p);

    Ast *getterNode = astGetter(name, isStatic, currentDepth, body);
    if (getterNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        astFree(body);
        return NULL;
    }

    if (!addSymbol(p, name, SYM_GETTER, TYPE_DYNAMIC, false, isStatic, 0, getterNode)) {
        free(name);
        astFree(getterNode);
        return NULL;
    }

    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    return getterNode;
}

/**
* @brief Syntakticky analyzuje definiciu settera
*
* Spracuje parameter a telo settera a vytvori AST uzol reprezentujuci setter.
* Registruje setter v tabulke symbolov.
*
* @param p Ukazovatel na strukturu Parser
* @param isStatic True, ak je setter staticky, inak false
* @param name Nazov settera
* @return Ukazovatel na AST uzol reprezentujuci setter, alebo NULL pri chybe
*/
static Ast *parseSetter(Parser *p, bool isStatic, char *name) {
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

    char *paramName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    updateToken(p);

    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(name);
        free(paramName);
        return NULL;
    }

    if (!funcAddTyped(p, name, 1, SYM_SETTER)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        free(paramName);
        return NULL;
    }
    scopePush(p);
    if (p->error) {
        free(name);
        free(paramName);
        return NULL;
    }
    p->functionDepth++;
    int currentDepth = p->functionDepth;

    if (!scopeAddLocal(p, paramName)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }

    char *paramNameForSymbol = func_strdup(paramName);
    if (paramNameForSymbol == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }

    char *paramNameForAst = func_strdup(paramName);
    if (paramNameForAst == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(paramNameForSymbol);
        scopePop(p);
        return NULL;
    }

    Ast *paramNode = astExId(paramNameForAst, p->functionDepth);
    int savedParamDepth = p->varDepth;
    if (paramNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(paramNameForSymbol);
        free(paramNameForAst);
        scopePop(p);
        return NULL;
    }

    if (!addSymbol(p, paramNameForSymbol, SYM_PARAMETER, TYPE_UNKNOWN, false, false, 0, paramNode)) {
        free(name);
        free(paramName);
        astFree(paramNode);
        scopePop(p);
        return NULL;
    }

    Ast *body = parseBlock(p);

    if (p->error) {
        p->functionDepth--;
        free(name);
        free(paramName);
        scopePop(p);
        return NULL;
    }
    p->functionDepth--;

    scopePop(p);

    char *setterParamName = func_strdup(paramName);
    if (setterParamName == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        astFree(body);
        return NULL;
    }

    Ast *setterNode = astSetter(name, isStatic, currentDepth, setterParamName, body);
    setterNode->ast.setter.paramDepth = savedParamDepth;
    if (setterNode == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(paramName);
        free(setterParamName);
        astFree(body);
        return NULL;
    }

    free(paramName);

    if (!addSymbol(p, name, SYM_SETTER, TYPE_NULL, false, isStatic, 1, setterNode)) {
        astFree(setterNode);
        return NULL;
    }

    if (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    return setterNode;
}

/**
* @brief Terminalne symboly pre precedencnu syntakticku analyzu vyrazu
*/
typedef enum { PSA_PLUS, PSA_MINUS, PSA_MUL, PSA_DIV, PSA_REL, PSA_LPAREN, PSA_RPAREN, PSA_ID, PSA_DOLLAR, PSA_COUNT } PsaTerminal;

/**
* @brief Precedencna tabulka pre precedencnu syntakticku analyzu vyrazu
*
* Urcuje vztah medzi vrchnym terminalom na zasobniku a dalsim terminalom na vstupe
* '<' - posun, '>' - redukcia, '=' - zhoda, ' ' - chyba / nedefinovana kombinacia
*/
static const char PSA_TABLE[PSA_COUNT][PSA_COUNT] = {
    // +     -     *     /     rel   (     )     id    $
    {'>', '>', '<', '<', '>', '<', '>', '<', '>'},  // +
    {'>', '>', '<', '<', '>', '<', '>', '<', '>'},  // -
    {'>', '>', '>', '>', '>', '<', '>', '<', '>'},  // *
    {'>', '>', '>', '>', '>', '<', '>', '<', '>'},  // /
    {'<', '<', '<', '<', '>', '<', '>', '<', '>'},  // rel
    {'<', '<', '<', '<', '<', '<', '=', '<', ' '},  // (
    {'>', '>', '>', '>', '>', ' ', '>', ' ', '>'},  // )
    {'>', '>', '>', '>', '>', ' ', '>', ' ', '>'},  // id
    {'<', '<', '<', '<', '<', '<', ' ', '<', '='}   // $
};

/**
* @brief Typ symbolu na zasobniku precedencnej syntaktickej analyzy
*
* Rozlisuje terminalne (operator, identifikator, dolar) a neterminalne (podvyraz E) symboly
*/
typedef enum { PSA_TERM, PSA_NONTERM } PsaKind;

/**
* @brief Symbol na zasobniku precedencnej syntaktickej analyzy
*
* Obsahuje informacie o type symbolu (terminalny/neterminalny), konkretnom terminale, ukazovatel na AST uzol pre neterminal a typ tokenu pre operator
*/
typedef struct {
    PsaKind kind;
    PsaTerminal term;
    Ast *node;
    TokenType token;
} PsaSymbol;

/**
* @brief Zasobnik pre precedencnu syntakticku analyzu vyrazu
*
* Obsahuje dynamicke pole symbolov, aktualnu velkost a kapacitu zasobnika
*/
typedef struct {
    PsaSymbol *data;
    size_t size;
    size_t capacity;
} PsaStack;

/**
* @brief Inicializuje zasobnik pre precedencnu syntakticku analyzu vyrazu
*
* @param stack Ukazovatel na strukturu zasobnika
*/
static void psa_init(PsaStack *stack) {
    stack->data = NULL;
    stack->size = 0;
    stack->capacity = 0;
}

/**
* @brief Prida symbol na vrchol zasobnika pre precedencnu syntakticku analyzu vyrazu
*
* Pri nedostatocnej kapacite zasobnika alokuje vacsiu pamat
*
* @param stack Ukazovatel na strukturu zasobnika
* @param symbol Symbol, ktory sa ma vlozit na zasobnik
*/
static void psa_push(PsaStack *stack, PsaSymbol symbol) {
    if (stack->size == stack->capacity) {
        size_t new_capacity = stack->capacity ? stack->capacity * 2 : 16;
        PsaSymbol *new_data = realloc(stack->data, new_capacity * sizeof(PsaSymbol));
        if (new_data == NULL) {
            exit(INTERNAL_ERROR);
        }
        stack->data = new_data;
        stack->capacity = new_capacity;
    }
    stack->data[stack->size++] = symbol;
}

/**
* @brief Prida terminalny symbol na vrchol zasobnika
*
* @param stack Ukazovatel na strukturu zasobnika
* @param t Terminalny symbol
* @param tok Typ tokenu
*/
static void psa_push_term(PsaStack *stack, PsaTerminal t, TokenType tok) {
    PsaSymbol s;
    s.kind = PSA_TERM;
    s.term = t;
    s.token = tok;
    s.node = NULL;
    psa_push(stack, s);
}

/**
* @brief Prida neterminalny symbol na vrchol zasobnika
*
* @param stack Ukazovatel na strukturu zasobnika
* @param node Ukazovatel na AST uzol reprezentujuci podvyraz
*/
static void psa_push_nonterm(PsaStack *stack, Ast *node) {
    PsaSymbol s;
    s.kind = PSA_NONTERM;
    s.term = PSA_ID;
    s.token = TOKEN_INVALID;
    s.node = node;
    psa_push(stack, s);
}

/**
* @brief Uvolni pamat zasobnika pre precedencnu syntakticku analyzu vyrazu
*
* @param stack Ukazovatel na strukturu zasobnika
*/
static void psa_free(PsaStack *stack) {
    free(stack->data);
    stack->data = NULL;
    stack->size = 0;
    stack->capacity = 0;
}

/**
* @brief Prevedie typ tokenu na prislusny terminal
*
* @param t Ukazovatel na token
* @return Prislusny terminal pre dany token
*/
static PsaTerminal psa_term_of_token(const Token *t) {
    switch (t->type) {
        case TOKEN_PLUS:
            return PSA_PLUS;
        case TOKEN_MINUS:
            return PSA_MINUS;
        case TOKEN_MUL:
            return PSA_MUL;
        case TOKEN_DIV:
            return PSA_DIV;

        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_LT:
        case TOKEN_LE:
        case TOKEN_GT:
        case TOKEN_GE:
        case TOKEN_KW_IS:
            return PSA_REL;

        case TOKEN_LPAREN:
            return PSA_ID;

        case TOKEN_INT:
        case TOKEN_FLOAT:
        case TOKEN_STRING:
        case TOKEN_KW_NULL:
        case TOKEN_KW_TRUE:
        case TOKEN_KW_FALSE:
        case TOKEN_ID:
        case TOKEN_GID:
        case TOKEN_KW_IFJ:
            return PSA_ID;

        case TOKEN_KW_NUM:
        case TOKEN_KW_STRING_T:
        case TOKEN_KW_NULL_T:
            return PSA_ID;

        default:
            return PSA_DOLLAR;
    }
}

/**
* @brief Skontroluje, ci dany token oznacuje koniec vyrazu
*
* @param t Typ tokenu
* @return True, ak token oznacuje koniec vyrazu, inak false
*/
static bool psa_is_expr_end(TokenType t) {
    switch (t) {
        case TOKEN_EOF:
        case TOKEN_EOL:
        case TOKEN_COMMA:
        case TOKEN_RBRACE:
        case TOKEN_RPAREN:
        case TOKEN_QUESTION:
        case TOKEN_COLON:
            return true;
        default:
            return false;
    }
}

/**
* @brief Nacita vrchny terminalny symbol zo zasobnika
*
* @param stack Ukazovatel na strukturu zasobnika
* @return Vrchny terminalny symbol na zasobniku, alebo PSA_DOLLAR, ak zasobnik neobsahuje ziadny terminal
*/
static PsaTerminal psa_top_terminal(PsaStack *stack) {
    for (int i = (int)stack->size - 1; i >= 0; --i) {
        if (stack->data[i].kind == PSA_TERM) {
            return stack->data[i].term;
        }
    }
    return PSA_DOLLAR;
}

/**
* @brief Pokusi sa vykonat jednu redukciu na PSA zasobniku
*
* Implementuje redukcne pravidla:
* ( E ) -> E
* E op E -> E
* 
* @param p Ukazovatel na strukturu Parser, ktora obsahuje error
* @param stack Ukazovatel na strukturu zasobnika
* @return True, ak bola redukcia uspesna, inak false
*/
static bool psa_reduce(Parser *p, PsaStack *stack) {
    if (stack->size < 1) {
        p->error = SYNTACTIC_ERROR;
        return false;
    }

    if (stack->size >= 3) {
        PsaSymbol s2 = stack->data[stack->size - 1];
        PsaSymbol s1 = stack->data[stack->size - 2];
        PsaSymbol s0 = stack->data[stack->size - 3];

        // ( E )
        if (s0.kind == PSA_TERM && s0.term == PSA_LPAREN && s1.kind == PSA_NONTERM && s2.kind == PSA_TERM && s2.term == PSA_RPAREN) {
            Ast *inner = s1.node;
            stack->size -= 3;
            psa_push_nonterm(stack, inner);
            return true;
        }

        // E op E
        if (s0.kind == PSA_NONTERM && s1.kind == PSA_TERM && s2.kind == PSA_NONTERM &&
            (s1.term == PSA_PLUS || s1.term == PSA_MINUS || s1.term == PSA_MUL || s1.term == PSA_DIV || s1.term == PSA_REL)) {
            Ast *lhs = s0.node;
            Ast *rhs = s2.node;
            TokenType op = s1.token;

            if (op == TOKEN_KW_IS) {
                if (rhs->type != AST_EX_TYPE) {
                    p->error = SYNTACTIC_ERROR;
                    return false;
                }
            }

            error_code se = check_binary_operation(p, op, lhs, rhs);
            if (se != NO_ERROR) {
                semantic_print_error(se, "binary expression");
                p->error = STATIC_SEM_COMPATIBILITY_ERROR;
                return false;
            }

            Ast *node = astExBinop(op, lhs, rhs);
            if (!node) {
                p->error = INTERNAL_ERROR;
                return false;
            }

            stack->size -= 3;
            psa_push_nonterm(stack, node);
            return true;
        }
    }

    p->error = SYNTACTIC_ERROR;
    return false;
}

/**
* @brief Syntakticky analyzuje primarny vyraz
*
* Spracovava:
* - unarne minus
* - literaly (int, float, string)
* - typove literaly (num, string, null)
* - null, true, false
* - zlozene vyrazy v zatvorkach
*
* @param p Ukazovatel na strukturu Parser, ktora obsahuje currentToken, error
* @return Ukazovatel na AST uzol reprezentujuci primarny vyraz, alebo NULL pri chybe
*/
static Ast *parsePrimary(Parser *p) {
    if (currentType(p) == TOKEN_MINUS) {
        updateToken(p);
        Ast *inner = parsePrimary(p);
        if (!inner) {
            return NULL;
        }
        return astExNeg(inner);
    }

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

        case TOKEN_KW_NUM:
        case TOKEN_KW_STRING_T:
        case TOKEN_KW_NULL_T:
            return parseTypeLiteral(p);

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

            if (currentType(p) == TOKEN_DOT) {
                updateToken(p);  // Zjedz DOT

                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }

                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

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
                        }
                    }

                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(name);
                        free(memberName);
                        astFreeList(args);
                        return NULL;
                    }

                    free(name);
                    return astExFuncCall(memberName, false, args);

                } else {
                    free(name);
                    Ast *getterCall = astExFuncCall(memberName, false, NULL);
                    getterCall->ast.ex_func_call.isGetter = true;
                    return astExFuncCall(memberName, false, NULL);
                }
            }

            if (accept(p, TOKEN_LPAREN)) {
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

            if (scopeFindAny(p, name)) {
                for (Symbol *s = p->symbolTable.symbols; s != NULL; s = s->next) {
                    if (strcmp(s->name, name) == 0) {
                        // s->name, s->symType, s->depth, s->functionDepth);
                    }
                }

                int d = findVarDepth(p, name);

                if (d < 0) {
                    Symbol *sym = findSymbol(p, name);
                    d = sym ? sym->depth : 0;
                }

                return astExId(name, d);
            }
            Symbol *getter = NULL;
            Symbol *current = p->symbolTable.symbols;
            while (current != NULL) {
                if (current->symType == SYM_GETTER && strcmp(current->name, name) == 0) {
                    getter = current;
                    break;
                }
                current = current->next;
            }

            if (getter != NULL) {
                Ast *getterCall = astExFuncCall(name, false, NULL);
                getterCall->ast.ex_func_call.isGetter = true;
                return getterCall;
            }

            return astExFuncCall(name, false, NULL);
        }

        case TOKEN_GID: {
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *gidName = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            updateToken(p);

            if (currentType(p) == TOKEN_DOT) {
                updateToken(p);

                if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(gidName);
                    return NULL;
                }

                char *memberName = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                updateToken(p);

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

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
                    return astExFuncCall(memberName, false, args);

                } else {
                    free(gidName);
                    Ast *getterCall = astExFuncCall(memberName, false, NULL);
                    getterCall->ast.ex_func_call.isGetter = true;
                    return getterCall;
                }
            }

            if (accept(p, TOKEN_LPAREN)) {
                AstList *args = NULL;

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

            if (!globalHasVar(p, gidName)) {
                globalAddVar(p, gidName);
            }
            return astExGid(gidName);
        }

        default:
            p->error = SYNTACTIC_ERROR;
            return NULL;
    }
}

/**
* @brief Precedencna syntakticka analyza vyrazu (PSA)
*
* Implementuje precedencnu syntakticku analyzu vyrazu pomocou PSA tabulky a zasobnika.
* Porovnava vrchny terminal na zasobniku s dalsim terminalom na vstupe a podla vztahu
* v PSA tabulke rozhoduje o posune alebo redukcii.
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci vyraz, alebo NULL pri chybe
*/
static Ast *psa_parse_expression(Parser *p) {
    PsaStack stack;
    psa_init(&stack);

    psa_push_term(&stack, PSA_DOLLAR, TOKEN_INVALID);
    
    TokenType last_token = TOKEN_INVALID;  

    for (;;) {
        TokenType tt = currentType(p);
        bool end = psa_is_expr_end(tt);

        PsaTerminal a = psa_top_terminal(&stack);
        PsaTerminal b = end ? PSA_DOLLAR : psa_term_of_token(&p->currentToken);

        if (a == PSA_DOLLAR && b == PSA_DOLLAR) {
            break;
        }

        if (tt == TOKEN_MINUS && last_token == TOKEN_MINUS) {
            p->error = SYNTACTIC_ERROR;
            psa_free(&stack);
            return NULL;
        }
        
        if (tt == TOKEN_MINUS && stack.size > 0) {
            if (stack.data[stack.size - 1].kind != PSA_NONTERM) {
                b = PSA_ID;
            }
        }

        char rel = PSA_TABLE[a][b];

        if (rel == '<' || rel == '=') {
            if (b == PSA_DOLLAR) {
                p->error = SYNTACTIC_ERROR;
                psa_free(&stack);
                return NULL;
            }

            if (b == PSA_ID) {
                Ast *node = parsePrimary(p);
                if (!node) {
                    psa_free(&stack);
                    return NULL;
                }
                psa_push_nonterm(&stack, node);
            } else {
                Token t = p->currentToken;
                last_token = t.type;  
                updateToken(p);
                psa_push_term(&stack, b, t.type);
            }
        } else if (rel == '>') {
            if (!psa_reduce(p, &stack)) {
                psa_free(&stack);
                return NULL;
            }
        } else {
            p->error = SYNTACTIC_ERROR;
            psa_free(&stack);
            return NULL;
        }
    }

    if (stack.size != 2 || stack.data[0].kind != PSA_TERM || stack.data[0].term != PSA_DOLLAR || stack.data[1].kind != PSA_NONTERM) {
        p->error = SYNTACTIC_ERROR;
        psa_free(&stack);
        return NULL;
    }

    Ast *result = stack.data[1].node;
    psa_free(&stack);
    return result;
}

/**
* @brief Najvyssia uroven syntaktickej analyzy vyrazu
*
* Spracovava ternarny operator, unarne minus a vola precedencnu syntakticku analyzu vyrazu.
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci vyraz, alebo NULL pri chybe
*/
static Ast *parseExpression(Parser *p) {
    Ast *a = psa_parse_expression(p);
    if (!a) {
        return NULL;
    }

    if (currentType(p) == TOKEN_QUESTION) {
        updateToken(p);

        Ast *true_expr = parseExpression(p);
        if (!true_expr) {
            return NULL;
        }

        expect(p, TOKEN_COLON);
        if (p->error) {
            return NULL;
        }

        Ast *false_expr = parseExpression(p);
        if (!false_expr) {
            return NULL;
        }

        Ast *tern = astExTernary(a, true_expr, false_expr);
        if (!tern) {
            p->error = INTERNAL_ERROR;
            return NULL;
        }
        return tern;
    }
    return a;
}

/**
* @brief Syntakticky analyzuje volanie zabudovanej funkcie Ifj.*
*
* Ocakava tvar 'Ifj.xxx(params)', overi existenciu funkcie, spracuje parametre a vytvori AST uzol volania Ifj funkcie.
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci volanie funkcie, alebo NULL pri chybe
*/
static Ast *parseIfjCall(Parser *p) {
    expect(p, TOKEN_DOT);
    if (p->error) return NULL;

    // metoda
    if (currentType(p) != TOKEN_ID || !p->currentToken.content.ident) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    char *methodName = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    updateToken(p);

    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(methodName);
        return NULL;
    }

    AstList *args = NULL;
    int argCount = 0;

    // parametre
    if (currentType(p) != TOKEN_RPAREN) {
        Ast *argument = parseExpression(p);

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

    char *fullName;
    if (func_asprintf(&fullName, "Ifj.%s", methodName) == -1) {
        p->error = INTERNAL_ERROR;
        free(methodName);
        astFreeList(args);
        return NULL;
    }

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
        p->error = SEM_UNDEFINED_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }

    if (funcSymbol->paramCount != argCount) {
        p->error = STATIC_SEM_PARAM_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }

    Ast *result = astExFuncCall(fullName, false, args);

    if (!result) {
        p->error = INTERNAL_ERROR;
        free(methodName);
        free(fullName);
        astFreeList(args);
        return NULL;
    }

    free(methodName);

    return result;
}

/**
* @brief Syntakticky analyzuje typy
*
* Spracovava typy: num, string, null
*
* @param p Ukazovatel na strukturu Parser
* @return Ukazovatel na AST uzol reprezentujuci typ, alebo NULL pri chybe
*/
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

// - - - hlavne parser funkcie - - -

/**
* @brief Inicializuje strukturu Parser
*
* @param p Ukazovatel na strukturu Parser
*/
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
    p->functionDepth = 0;
    p->scopeDepth = 0;
    p->varDepth = 0;
    initSymbolTable(p);
    initBuiltinFunctions(p);
}

/**
* @brief Uvolni pamat struktury Parser
*
* @param p Ukazovatel na strukturu Parser
*/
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

    p->scopeDepth = 0;

    scanner_deinit();
}

/**
* @brief Hlavna riadiaca funkcia syntaktickej analyzy
*
* Spusta syntakticku analyzu celeho programu v jazyku IFJ25.
* Pri chybe nastavuje p->error a vracia prislusny error_code.
*
* @param p Ukazovatel na strukturu Parser
* @return NO_ERROR pri uspesnej analyze, inak prislusny error_code
*/
error_code parse(Parser *p) {
    if (p == NULL) return INTERNAL_ERROR;

    if (updateToken(p) != NO_ERROR) return p->error;

    parseProlog(p);
    if (p->error) return p->error;

    scopePush(p);
    if (p->error) return p->error;

    parseClass(p);
    if (p->error) return p->error;

    while (currentType(p) == TOKEN_EOL) {
        updateToken(p);
    }

    if (currentType(p) != TOKEN_EOF) {
        return SYNTACTIC_ERROR;
    }

    scopePop(p);

    if (!p->sawMain) {
        return SEM_UNDEFINED_ERROR;
    }

    // Kontrola všetkých volaní funkcií
    error_code semResult = check_all_function_calls(p);
    if (semResult != NO_ERROR) {
        return semResult;
    }

    return NO_ERROR;
}
