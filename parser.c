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

static void init_builtin_functions(Parser *p);
static void init_symbol_table(Parser *p);
static void free_symbol_table(Parser *p);

static bool add_symbol(Parser *p, const char *name, SymbolType symType, DataType dataType, bool isGlobal, bool isStatic, int paramCount,
                      Ast *definition);

static error_code update_token(Parser *p);
static TokenType current_type(Parser *p);

static bool accept(Parser *p, TokenType type);
static void expect(Parser *p, TokenType type);

static void scope_push(Parser *p);
static void scope_pop(Parser *p);
static bool scope_add_local(Parser *p, const char *name);
static bool scope_find_any(Parser *p, const char *name);

static bool global_add_var(Parser *p, const char *name);
static bool global_has_var(Parser *p, const char *name);

static bool func_add(Parser *p, const char *name, int paramCount);

static void parse_prolog(Parser *p);
static void parse_class(Parser *p);
static Ast *parse_function(Parser *p);
static Ast *parse_regular_function(Parser *p, bool isStatic, char *name);
static Ast *parse_getter(Parser *p, bool isStatic, char *name);
static Ast *parse_setter(Parser *p, bool isStatic, char *name);
static Ast *parse_block(Parser *p);
static Ast *parse_statement(Parser *p);
static Ast *parse_expression(Parser *p);
static Ast *parse_primary(Parser *p);
static Ast *parse_type_literal(Parser *p);
static Ast *parse_ifj_call(Parser *p);

// - - - - - - definicia funkcii - - - - - -

/**
* @brief Inicializuje zabudovane funkcie v tabulke symbolov
* 
* Do globalnej tabulky symbolov symbolTable prida zabudovane funkcie jazyka IFJ25.
* Eviduje ich nazvy, typy navratovych hodnot a pocet parametrov.
*
* @param p Ukazovatel na strukturu Parser
*/
static void init_builtin_functions(Parser *p) {
    add_symbol(p, "Ifj.read_str", SYM_BUILTIN, TYPE_STRING, true, true, 0, NULL);
    add_symbol(p, "Ifj.read_num", SYM_BUILTIN, TYPE_NUM, true, true, 0, NULL);
    add_symbol(p, "Ifj.write", SYM_BUILTIN, TYPE_NULL, true, true, 1, NULL);
    add_symbol(p, "Ifj.floor", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    add_symbol(p, "Ifj.str", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    add_symbol(p, "Ifj.length", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    add_symbol(p, "Ifj.substring", SYM_BUILTIN, TYPE_STRING, true, true, 3, NULL);
    add_symbol(p, "Ifj.strcmp", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    add_symbol(p, "Ifj.ord", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    add_symbol(p, "Ifj.chr", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);

    add_symbol(p, "write", SYM_BUILTIN, TYPE_NULL, true, true, 1, NULL);
    add_symbol(p, "read_str", SYM_BUILTIN, TYPE_STRING, true, true, 0, NULL);
    add_symbol(p, "read_num", SYM_BUILTIN, TYPE_NUM, true, true, 0, NULL);
    add_symbol(p, "floor", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    add_symbol(p, "str", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);
    add_symbol(p, "length", SYM_BUILTIN, TYPE_NUM, true, true, 1, NULL);
    add_symbol(p, "substring", SYM_BUILTIN, TYPE_STRING, true, true, 3, NULL);
    add_symbol(p, "strcmp", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    add_symbol(p, "ord", SYM_BUILTIN, TYPE_NUM, true, true, 2, NULL);
    add_symbol(p, "chr", SYM_BUILTIN, TYPE_STRING, true, true, 1, NULL);

    func_add(p, "Ifj.read_str", 0);
    func_add(p, "Ifj.read_num", 0);
    func_add(p, "Ifj.write", 1);
    func_add(p, "Ifj.floor", 1);
    func_add(p, "Ifj.str", 1);
    func_add(p, "Ifj.length", 1);
    func_add(p, "Ifj.substring", 3);
    func_add(p, "Ifj.strcmp", 2);
    func_add(p, "Ifj.ord", 2);
    func_add(p, "Ifj.chr", 1);

    func_add(p, "write", 1);
    func_add(p, "read_str", 0);
    func_add(p, "read_num", 0);
    func_add(p, "floor", 1);
    func_add(p, "str", 1);
    func_add(p, "length", 1);
    func_add(p, "substring", 3);
    func_add(p, "strcmp", 2);
    func_add(p, "ord", 2);
    func_add(p, "chr", 1);
}

/** 
* @brief Inicializuje prazdnu tabulku symbolov
*
* @param p Ukazovatel na strukturu Parser
*/
static void init_symbol_table(Parser *p) {
    p->symbolTable.symbols = NULL;
    p->symbolTable.count = 0;
}

/**
* @brief Uvolni pamat obsadenu tabulkou symbolov
*
* @param p Ukazovatel na strukturu Parser
*/
static void free_symbol_table(Parser *p) {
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
static bool func_add_typed(Parser *p, const char *name, int paramCount, SymbolType symType) {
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
static bool func_add(Parser *p, const char *name, int paramCount) {
    return func_add_typed(p, name, paramCount, SYM_FUNCTION);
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
static bool add_symbol(Parser *p, const char *name, SymbolType symType, DataType dataType, bool isGlobal, bool isStatic, int paramCount,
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

    Symbol *new_sym = (Symbol *)calloc(1, sizeof(Symbol));
    if (new_sym == NULL) {
        p->error = INTERNAL_ERROR;
        return false;
    }

    new_sym->name = func_strdup(name);
    if (new_sym->name == NULL) {
        free(new_sym);
        p->error = INTERNAL_ERROR;
        return false;
    }
    new_sym->symType = symType;
    new_sym->dataType = dataType;
    new_sym->isGlobal = isGlobal;
    new_sym->isStatic = isStatic;
    new_sym->paramCount = paramCount;

    if (isGlobal) {
        new_sym->depth = 0;
    } else {
        if (symType == SYM_PARAMETER) {
            new_sym->depth = p->functionDepth;
        } else {
            new_sym->depth = p->varDepth;
        }
        new_sym->functionDepth = p->functionDepth;
    }

    new_sym->definition = definition;
    new_sym->next = p->symbolTable.symbols;
    p->symbolTable.symbols = new_sym;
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
static error_code update_token(Parser *p) {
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
static TokenType current_type(Parser *p) {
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

    if (current_type(p) != type) {
        return false;
    }

    error_code status = update_token(p);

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
static void scope_push(Parser *p) {
    Scope *new_scope = (Scope *)calloc(1, sizeof(Scope));
    if (new_scope == NULL) {
        p->error = INTERNAL_ERROR;
        return;
    }
    new_scope->locals = htab_init(1000);
    if (new_scope->locals == NULL) {
        free(new_scope);
        p->error = INTERNAL_ERROR;
        return;
    }
    new_scope->parent = p->scopeTop;
    p->scopeTop = new_scope;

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
static void scope_pop(Parser *p) {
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
static bool scope_add_local(Parser *p, const char *name) {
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
static bool scope_find_any(Parser *p, const char *name) {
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
static bool global_add_var(Parser *p, const char *name) {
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
static bool global_has_var(Parser *p, const char *name) {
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
static void parse_prolog(Parser *p) {
    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    expect(p, TOKEN_KW_IMPORT);
    if (p->error) return;

    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    if (current_type(p) != TOKEN_STRING || strcmp(p->currentToken.content.str_val, "ifj25") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    update_token(p);

    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    expect(p, TOKEN_KW_FOR);
    if (p->error) return;

    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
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
static void parse_class(Parser *p) {
    
    while(current_type(p) == TOKEN_EOL){
        update_token(p);
    }

    expect(p, TOKEN_KW_CLASS);
    if (p->error) return;

    if (current_type(p) != TOKEN_ID || p->currentToken.content.ident == NULL || strcmp(p->currentToken.content.ident, "Program") != 0) {
        p->error = SYNTACTIC_ERROR;
        return;
    }
    update_token(p);

    expect(p, TOKEN_LBRACE);
    if (p->error) return;

    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    if (p->root == NULL) {
        p->root = ast_program();
    }

    

    // int funcCount = 0;
    while (current_type(p) != TOKEN_RBRACE && current_type(p) != TOKEN_EOF && p->error == NO_ERROR) {
        if (current_type(p) == TOKEN_EOL) {
            update_token(p);
            continue;
        }

        

        Ast *func = parse_function(p);
        if (p->error) {
            
            return;
        }

        if (ast_list_append(&p->root->ast.program.functions, func) == NULL) {
            p->error = INTERNAL_ERROR;
            ast_free(func);
            return;
        }

        while (current_type(p) == TOKEN_EOL) {
            update_token(p);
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
static Ast *parse_block(Parser *p) {
    expect(p, TOKEN_LBRACE);
    if (p->error) return NULL;

    scope_push(p);
    if (p->error) return NULL;

    // Preskočiť EOLy na začiatku bloku
    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    Ast *block = ast_block();
    if (block == NULL) {
        scope_pop(p);
        return NULL;
    }

    while (current_type(p) != TOKEN_RBRACE && current_type(p) != TOKEN_EOF && p->error == NO_ERROR) {
        Ast *statement = parse_statement(p);

        if (p->error) {
            scope_pop(p);
            return NULL;
        }

        if (statement != NULL) {
            if (ast_list_append(&block->ast.block.statements, statement) == NULL) {
                p->error = INTERNAL_ERROR;
                scope_pop(p);
                return NULL;
            }
        }

        while (current_type(p) == TOKEN_EOL) {
            update_token(p);
        }

        if (statement == NULL && current_type(p) != TOKEN_RBRACE && current_type(p) != TOKEN_EOF) {
            p->error = SYNTACTIC_ERROR;
            scope_pop(p);
            return NULL;
        }
    }

    if (p->error) {
        scope_pop(p);
        return NULL;
    }

    expect(p, TOKEN_RBRACE);
    if (p->error) {
        scope_pop(p);
        return NULL;
    }

    if (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    scope_pop(p);
    return block;
}

/**
* @brief Vyhlada symbol v tabulke symbolov podla mena
* 
* @param p Ukazovatel na strukturu Parser
* @param name Nazov symbolu
* @return Ukazovatel na strukturu Symbol, ak bol symbol najdeny, inak NULL
*/
static Symbol *find_symbol(Parser *p, const char *name) {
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
* @param func_name Nazov funkcie
* @return Ukazovatel na AST uzol reprezentujuci funkciu, alebo NULL pri chybe
*/
static Ast *parse_regular_function(Parser *p, bool isStatic, char *func_name) {
    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(func_name);
        return NULL;
    }

    scope_push(p);
    if (p->error) {
        free(func_name);
        return NULL;
    }

    p->functionDepth++;
    int current_depth = p->functionDepth;
    AstList *params = NULL;
    int paramCount = 0;

    if (current_type(p) != TOKEN_RPAREN) {
        if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
            p->error = SYNTACTIC_ERROR;
            free(func_name);
            scope_pop(p);
            return NULL;
        }
        char *param_name = p->currentToken.content.ident;
        p->currentToken.content.ident = NULL;

        if (!scope_add_local(p, param_name)) {
            p->error = SEM_REDEF_ERROR;
            free(func_name);
            free(param_name);
            scope_pop(p);
            ast_free_list(params);
            return NULL;
        }

        Ast *param_node = ast_ex_id(param_name, p->functionDepth);
        if (param_node == NULL || ast_list_append(&params, param_node) == NULL) {
            p->error = INTERNAL_ERROR;
            free(func_name);
            if (param_node != NULL) ast_free(param_node);
            scope_pop(p);
            ast_free_list(params);
            return NULL;
        }

        DataType param_type = TYPE_DYNAMIC;
        if (!add_symbol(p, param_name, SYM_PARAMETER, param_type, false, false, 0, param_node)) {
            free(func_name);
            scope_pop(p);
            ast_free_list(params);
            return NULL;
        }
        paramCount++;
        update_token(p);

        while (current_type(p) == TOKEN_COMMA) {
            update_token(p);

            if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                free(func_name);
                scope_pop(p);
                ast_free_list(params);
                return NULL;
            }

            char *paramNames = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;

            if (!scope_add_local(p, paramNames)) {
                p->error = SEM_REDEF_ERROR;
                free(func_name);
                free(paramNames);
                scope_pop(p);
                ast_free_list(params);
                return NULL;
            }

            Ast *newNode = ast_ex_id(paramNames, p->functionDepth);
            if (newNode == NULL || ast_list_append(&params, newNode) == NULL) {
                p->error = INTERNAL_ERROR;
                free(func_name);
                if (newNode != NULL) ast_free(newNode);
                scope_pop(p);
                ast_free_list(params);
                return NULL;
            }

            if (!add_symbol(p, paramNames, SYM_PARAMETER, TYPE_UNKNOWN, false, false, 0, newNode)) {
                free(func_name);
                free(paramNames);
                scope_pop(p);
                ast_free_list(params);
                return NULL;
            }
            paramCount++;
            update_token(p);
        }
    }

    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(func_name);
        scope_pop(p);
        ast_free_list(params);
        return NULL;
    }

    if (!add_symbol(p, func_name, SYM_FUNCTION, TYPE_DYNAMIC, false, isStatic, paramCount, NULL)) {
        free(func_name);
        scope_pop(p);
        ast_free_list(params);
        if (p->error == NO_ERROR) {
            p->error = SEM_REDEF_ERROR;
        }
        return NULL;
    }

    if (!func_add_typed(p, func_name, paramCount, SYM_FUNCTION)) {
        p->error = SEM_REDEF_ERROR;
        free(func_name);
        scope_pop(p);
        ast_free_list(params);
        return NULL;
    }

    Ast *body = parse_block(p);

    if (p->error) {
        p->functionDepth--;
        free(func_name);
        scope_pop(p);
        ast_free_list(params);
        return NULL;
    }
    p->functionDepth--;

    scope_pop(p);

    Ast *func = ast_func(func_name, isStatic, current_depth);
    func->ast.func.params = params;
    func->ast.func.body = body;

    if (isStatic && strcmp(func_name, "main") == 0 && paramCount == 0) {
        p->sawMain = true;
    }

    Symbol *current = p->symbolTable.symbols;
    while (current != NULL) {
        if (current->symType == SYM_FUNCTION && strcmp(current->name, func_name) == 0 && current->paramCount == paramCount) {
            current->definition = func;
            break;
        }
        current = current->next;
    }

    if (current_type(p) == TOKEN_EOL) {
        update_token(p);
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
static Ast *parse_function(Parser *p) {
    if (p->functionDepth > 0) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    if (current_type(p) != TOKEN_KW_STATIC) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    update_token(p);
    bool isStatic = true;

    if (current_type(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }
    char *func_name = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    update_token(p);

    if (current_type(p) == TOKEN_ASSIGN) {
        return parse_setter(p, isStatic, func_name);
    } else if (current_type(p) == TOKEN_LBRACE) {
        return parse_getter(p, isStatic, func_name);
    } else {
        return parse_regular_function(p, isStatic, func_name);
    }
}

/**
* @brief Najde vhodnu hlbku premennej alebo parametra v tabulke symbolov
*
* @param p Ukazovatel na strukturu Parser
* @param name Nazov premennej
* @return Hlbka premennej alebo parametra, alebo 0 ak nebola najdena
*/
static int find_var_depth(Parser *p, const char *name) {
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
static Ast *parse_statement(Parser *p) {
    if (current_type(p) == TOKEN_KW_STATIC) {
        if (p->functionDepth > 0) {
            p->error = SYNTACTIC_ERROR;
            return NULL;
        }
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    switch (current_type(p)) {
        case TOKEN_LBRACE: {
            return parse_block(p);
        }
        case TOKEN_KW_VAR: {
            update_token(p);

            if (current_type(p) != TOKEN_ID || p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *var_name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            update_token(p);

            Symbol *existing = p->symbolTable.symbols;
            while (existing != NULL) {
                if (existing->symType == SYM_PARAMETER && strcmp(existing->name, var_name) == 0 && existing->depth == p->varDepth - 1) {
                    p->error = SEM_REDEF_ERROR;
                    free(var_name);
                    return NULL;
                }
                existing = existing->next;
            }
            if (!scope_add_local(p, var_name)) {
                p->error = SEM_REDEF_ERROR;
                free(var_name);
                return NULL;
            }

            if (!add_symbol(p, var_name, SYM_VARIABLE, TYPE_UNKNOWN, false, false, 0, NULL)) {
                free(var_name);
                if (p->error == NO_ERROR) {
                    p->error = SEM_REDEF_ERROR;
                }
                return NULL;
            }

            int depth = p->varDepth;

            if (accept(p, TOKEN_ASSIGN)) {
                Ast *expr = parse_expression(p);

                DataType inferred_type = infer_type_from_expression(p, expr);
                Symbol *current = p->symbolTable.symbols;
                while (current != NULL) {
                    if (current->symType == SYM_VARIABLE && strcmp(current->name, var_name) == 0) {
                        current->dataType = inferred_type;
                        break;
                    }
                    current = current->next;
                }

                if (current_type(p) == TOKEN_EOL) {
                    update_token(p);
                    Ast *result_node = ast_st_assign(var_name, expr);
                    result_node->ast.st_assign.varDepth = depth;
                    return result_node;
                } else {
                    p->error = SYNTACTIC_ERROR;
                    free(var_name);
                    ast_free(expr);
                    return NULL;
                }
            } else {
                if (current_type(p) == TOKEN_EOL) {
                    update_token(p);
                } else {
                    p->error = SYNTACTIC_ERROR;
                    free(var_name);
                    return NULL;
                }

                Ast *result_node = ast_st_var(var_name);
                result_node->ast.st_var.varDepth = depth;
                return result_node;
            }
        }

        case TOKEN_KW_IF: {
            update_token(p);
            expect(p, TOKEN_LPAREN);
            if (p->error) return NULL;

            p->allowIs = true;
            Ast *condition = parse_expression(p);
            p->allowIs = false;

            if (p->error) return NULL;

            expect(p, TOKEN_RPAREN);
            if (p->error) {
                ast_free(condition);
                return NULL;
            }

            Ast *if_block = parse_block(p);
            if (p->error) {
                ast_free(condition);
                return NULL;
            }

            Ast *else_block = NULL;
            if (accept(p, TOKEN_KW_ELSE)) {
                else_block = parse_block(p);
                if (p->error) {
                    ast_free(condition);
                    ast_free(if_block);
                    return NULL;
                }
            }

            return ast_st_if(condition, if_block, else_block);
        }

        case TOKEN_KW_WHILE: {
            update_token(p);
            expect(p, TOKEN_LPAREN);
            if (p->error) return NULL;

            p->allowIs = true;
            Ast *condition = parse_expression(p);
            p->allowIs = false;

            if (p->error) return NULL;
            expect(p, TOKEN_RPAREN);
            if (p->error) {
                ast_free(condition);
                return NULL;
            }
            Ast *body = parse_block(p);
            if (p->error) {
                ast_free(condition);
                return NULL;
            }
            return ast_st_while(condition, body);
        }

        case TOKEN_KW_RETURN: {
            update_token(p);
            Ast *expr = NULL;
            if (current_type(p) != TOKEN_EOL && current_type(p) != TOKEN_RBRACE) {
                expr = parse_expression(p);
                if (p->error) {
                    return NULL;
                }
            }

            if (current_type(p) == TOKEN_EOL) {
                update_token(p);
            } else if (current_type(p) != TOKEN_RBRACE) {
                p->error = SYNTACTIC_ERROR;
                ast_free(expr);
                return NULL;
            }

            return ast_st_return(expr);
        }

        case TOKEN_KW_IFJ: {
            update_token(p);
            Ast *ifjCall = parse_ifj_call(p);
            if (p->error) {
                return NULL;
            }
            return ast_st_ex(ifjCall);
        }

        case TOKEN_ID: {
            bool is_gid = false;
            if (!p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            update_token(p);

            if (current_type(p) == TOKEN_LPAREN) {
                update_token(p);
                AstList *args = NULL;

                if (current_type(p) != TOKEN_RPAREN) {
                    Ast *argument = parse_expression(p);
                    if (p->error) {
                        free(name);
                        ast_free(argument);
                        return NULL;
                    }
                    if (ast_list_append(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        ast_free_list(args);
                        return NULL;
                    }

                    while (current_type(p) == TOKEN_COMMA) {
                        update_token(p);
                        Ast *nextArgument = parse_expression(p);
                        if (p->error) {
                            free(name);
                            ast_free_list(args);
                            return NULL;
                        }
                        if (ast_list_append(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            ast_free(nextArgument);
                            ast_free_list(args);
                            return NULL;
                        }
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    ast_free_list(args);
                    return NULL;
                }

                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    ast_free_list(args);
                    return NULL;
                }

                Ast *funcCall = ast_ex_func_call(name, is_gid, args);
                return ast_st_ex(funcCall);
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
                    Ast *expr = parse_expression(p);
                    if (p->error) {
                        free(name);
                        ast_free(expr);
                        return NULL;
                    }

                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        ast_free(expr);
                        return NULL;
                    }

                    AstList *args = NULL;
                    if (ast_list_append(&args, expr) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        ast_free(expr);
                        return NULL;
                    }

                    Ast *setter_call = ast_ex_func_call(name, false, args);
                    setter_call->ast.ex_func_call.isSetter = true;
                    return ast_st_ex(setter_call);
                }

                if (!scope_find_any(p, name)) {
                    p->error = SEM_UNDEFINED_ERROR;
                    free(name);
                    return NULL;
                }

                Ast *expr = parse_expression(p);
                if (p->error) {
                    free(name);
                    ast_free(expr);
                    return NULL;
                }

                int depth = find_var_depth(p, name);
                if (depth < 0) {
                    depth = 0;
                }

                Symbol *symbol_to_update = p->symbolTable.symbols;
                while (symbol_to_update != NULL) {
                    if (symbol_to_update->symType == SYM_VARIABLE && strcmp(symbol_to_update->name, name) == 0) {
                        /*DataType newType = infer_type_from_expression(p, expr);

                        if (newType != TYPE_UNKNOWN) {
                            printf("DEBUG: Updating symbol '%s' type from %d to %d\n",
                                name, symbol_to_update->dataType, newType);
                            symbol_to_update->dataType = newType;
                        }*/
                        break;
                    }
                    symbol_to_update = symbol_to_update->next;
                }

                if (current_type(p) == TOKEN_EOL) {
                    update_token(p);
                }

                Ast *assign_node = ast_st_assign(name, expr);
                assign_node->ast.st_assign.varDepth = depth;
                return assign_node;
            } else {
                p->error = SYNTACTIC_ERROR;
                free(name);
                return NULL;
            }
        }

        case TOKEN_GID: {
            bool is_gid = (current_type(p) == TOKEN_GID);
            if (!p->currentToken.content.ident) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            update_token(p);

            if (is_gid && current_type(p) == TOKEN_DOT) {
                update_token(p);

                if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }

                char *member_name = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                update_token(p);

                if (accept(p, TOKEN_ASSIGN)) {
                    Ast *expr = parse_expression(p);
                    if (p->error) {
                        free(name);
                        free(member_name);
                        ast_free(expr);
                        return NULL;
                    }

                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        free(member_name);
                        ast_free(expr);
                        return NULL;
                    }

                    AstList *args = NULL;
                    if (ast_list_append(&args, expr) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        free(member_name);
                        ast_free(expr);
                        return NULL;
                    }

                    free(name);
                    Ast *setter_call = ast_ex_func_call(member_name, false, args);
                    setter_call->ast.ex_func_call.isSetter = true;
                    return ast_st_ex(setter_call);
                }

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

                    if (current_type(p) != TOKEN_RPAREN) {
                        Ast *argument = parse_expression(p);
                        if (p->error) {
                            free(name);
                            free(member_name);
                            ast_free(argument);
                            return NULL;
                        }
                        if (ast_list_append(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            free(member_name);
                            ast_free(argument);
                            ast_free_list(args);
                            return NULL;
                        }

                        while (current_type(p) == TOKEN_COMMA) {
                            update_token(p);
                            Ast *nextArgument = parse_expression(p);
                            if (p->error) {
                                free(name);
                                free(member_name);
                                ast_free_list(args);
                                return NULL;
                            }
                            if (ast_list_append(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(name);
                                free(member_name);
                                ast_free(nextArgument);
                                ast_free_list(args);
                                return NULL;
                            }
                        }
                    }

                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(name);
                        free(member_name);
                        ast_free_list(args);
                        return NULL;
                    }

                    expect(p, TOKEN_EOL);
                    if (p->error) {
                        free(name);
                        free(member_name);
                        ast_free_list(args);
                        return NULL;
                    }

                    free(name);
                    Ast *getter_call = ast_ex_func_call(member_name, false, NULL);
                    getter_call->ast.ex_func_call.isSetter = true;
                    return ast_st_ex(getter_call);
                }

                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    free(member_name);
                    return NULL;
                }

                free(name);
                Ast *getter_call = ast_ex_func_call(member_name, false, NULL);
                return ast_st_ex(getter_call);
            }

            if (current_type(p) == TOKEN_LPAREN) {
                update_token(p);
                AstList *args = NULL;

                if (current_type(p) != TOKEN_RPAREN) {
                    Ast *argument = parse_expression(p);
                    if (p->error) {
                        free(name);
                        ast_free(argument);
                        return NULL;
                    }
                    if (ast_list_append(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        ast_free(argument);
                        ast_free_list(args);
                        return NULL;
                    }

                    while (current_type(p) == TOKEN_COMMA) {
                        update_token(p);
                        Ast *nextArgument = parse_expression(p);
                        if (p->error) {
                            free(name);
                            ast_free_list(args);
                            return NULL;
                        }
                        if (ast_list_append(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            ast_free(nextArgument);
                            ast_free_list(args);
                            return NULL;
                        }
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    ast_free_list(args);
                    return NULL;
                }

                expect(p, TOKEN_EOL);
                if (p->error) {
                    free(name);
                    ast_free_list(args);
                    return NULL;
                }

                Ast *funcCall = ast_ex_func_call(name, is_gid, args);
                return ast_st_ex(funcCall);
            }

            else if (accept(p, TOKEN_ASSIGN)) {
                if (is_gid) {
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

                    if (!global_has_var(p, name)) {
                        if (!global_add_var(p, name)) {
                            p->error = SEM_REDEF_ERROR;
                            free(name);
                            return NULL;
                        }
                        if (!add_symbol(p, name, SYM_VARIABLE, TYPE_UNKNOWN, true, false, 0, NULL)) {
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

                    if (setter == NULL && !scope_find_any(p, name)) {
                        p->error = SEM_UNDEFINED_ERROR;
                        free(name);
                        return NULL;
                    }
                }

                Ast *expr = parse_expression(p);
                if (p->error) {
                    free(name);
                    ast_free(expr);
                    return NULL;
                }

                int depth = 0;
                Symbol *sym = find_symbol(p, name);
                if (sym) depth = sym->depth;
                if (current_type(p) == TOKEN_EOL) {
                    update_token(p);
                }

                Ast *assign_node = ast_st_assign(name, expr);
                assign_node->ast.st_assign.varDepth = depth;
                return assign_node;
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
static Ast *parse_getter(Parser *p, bool isStatic, char *name) {
    if (!func_add_typed(p, name, 0, SYM_GETTER)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        return NULL;
    }

    scope_push(p);
    if (p->error) {
        free(name);
        return NULL;
    }

    p->functionDepth++;
    int current_depth = p->functionDepth;
    Ast *body = parse_block(p);

    if (p->error) {
        p->functionDepth--;
        free(name);
        scope_pop(p);
        return NULL;
    }
    p->functionDepth--;

    scope_pop(p);

    Ast *getter_node = ast_getter(name, isStatic, current_depth, body);
    if (getter_node == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        ast_free(body);
        return NULL;
    }

    if (!add_symbol(p, name, SYM_GETTER, TYPE_DYNAMIC, false, isStatic, 0, getter_node)) {
        free(name);
        ast_free(getter_node);
        return NULL;
    }

    if (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    return getter_node;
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
static Ast *parse_setter(Parser *p, bool isStatic, char *name) {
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

    if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
        p->error = SYNTACTIC_ERROR;
        free(name);
        return NULL;
    }

    char *param_name = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    update_token(p);

    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(name);
        free(param_name);
        return NULL;
    }

    if (!func_add_typed(p, name, 1, SYM_SETTER)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        free(param_name);
        return NULL;
    }
    scope_push(p);
    if (p->error) {
        free(name);
        free(param_name);
        return NULL;
    }
    p->functionDepth++;
    int current_depth = p->functionDepth;

    if (!scope_add_local(p, param_name)) {
        p->error = SEM_REDEF_ERROR;
        free(name);
        free(param_name);
        scope_pop(p);
        return NULL;
    }

    char *paramNameForSymbol = func_strdup(param_name);
    if (paramNameForSymbol == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(param_name);
        scope_pop(p);
        return NULL;
    }

    char *param_name_for_ast = func_strdup(param_name);
    if (param_name_for_ast == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(param_name);
        free(paramNameForSymbol);
        scope_pop(p);
        return NULL;
    }

    Ast *param_node = ast_ex_id(param_name_for_ast, p->functionDepth);
    int savedParamDepth = p->varDepth;
    if (param_node == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(param_name);
        free(paramNameForSymbol);
        free(param_name_for_ast);
        scope_pop(p);
        return NULL;
    }

    if (!add_symbol(p, paramNameForSymbol, SYM_PARAMETER, TYPE_UNKNOWN, false, false, 0, param_node)) {
        free(name);
        free(param_name);
        ast_free(param_node);
        scope_pop(p);
        return NULL;
    }

    Ast *body = parse_block(p);

    if (p->error) {
        p->functionDepth--;
        free(name);
        free(param_name);
        scope_pop(p);
        return NULL;
    }
    p->functionDepth--;

    scope_pop(p);

    char *setterParamName = func_strdup(param_name);
    if (setterParamName == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(param_name);
        ast_free(body);
        return NULL;
    }

    Ast *setter_node = ast_setter(name, isStatic, current_depth, setterParamName, body);
    setter_node->ast.setter.paramDepth = savedParamDepth;
    if (setter_node == NULL) {
        p->error = INTERNAL_ERROR;
        free(name);
        free(param_name);
        free(setterParamName);
        ast_free(body);
        return NULL;
    }

    free(param_name);

    if (!add_symbol(p, name, SYM_SETTER, TYPE_NULL, false, isStatic, 1, setter_node)) {
        ast_free(setter_node);
        return NULL;
    }

    if (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    return setter_node;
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

            Ast *node = ast_ex_binop(op, lhs, rhs);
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
static Ast *parse_primary(Parser *p) {
    if (current_type(p) == TOKEN_MINUS) {
        update_token(p);
        Ast *inner = parse_primary(p);
        if (!inner) {
            return NULL;
        }
        return ast_ex_neg(inner);
    }

    switch (current_type(p)) {
        case TOKEN_INT: {
            double value = (double)p->currentToken.content.int_val;
            update_token(p);
            return ast_ex_num(value);
        }

        case TOKEN_FLOAT: {
            double value = p->currentToken.content.float_val;
            update_token(p);
            return ast_ex_num(value);
        }

        case TOKEN_STRING: {
            if (p->currentToken.content.str_val == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }
            char *value = p->currentToken.content.str_val;
            p->currentToken.content.str_val = NULL;
            update_token(p);
            return ast_ex_string(value);
        }

        case TOKEN_KW_NUM:
        case TOKEN_KW_STRING_T:
        case TOKEN_KW_NULL_T:
            return parse_type_literal(p);

        case TOKEN_KW_NULL: {
            update_token(p);
            return ast_ex_null();
        }

        case TOKEN_KW_TRUE: {
            update_token(p);
            return ast_ex_bool(true);
        }

        case TOKEN_KW_FALSE: {
            update_token(p);
            return ast_ex_bool(false);
        }

        case TOKEN_LPAREN: {
            update_token(p);
            Ast *expr = parse_expression(p);
            if (p->error) return NULL;
            expect(p, TOKEN_RPAREN);
            if (p->error) {
                ast_free(expr);
                return NULL;
            }
            return expr;
        }

        case TOKEN_KW_IFJ: {
            update_token(p);
            return parse_ifj_call(p);
        }

        case TOKEN_ID: {
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            update_token(p);

            if (current_type(p) == TOKEN_DOT) {
                update_token(p);  // Zjedz DOT

                if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(name);
                    return NULL;
                }

                char *member_name = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                update_token(p);

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

                    if (current_type(p) != TOKEN_RPAREN) {
                        Ast *argument = parse_expression(p);
                        if (p->error) {
                            free(name);
                            free(member_name);
                            ast_free(argument);
                            return NULL;
                        }
                        if (ast_list_append(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            free(member_name);
                            ast_free_list(args);
                            return NULL;
                        }

                        while (current_type(p) == TOKEN_COMMA) {
                            update_token(p);
                            Ast *nextArgument = parse_expression(p);
                            if (p->error) {
                                free(name);
                                free(member_name);
                                ast_free_list(args);
                                return NULL;
                            }
                            if (ast_list_append(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(name);
                                free(member_name);
                                ast_free(nextArgument);
                                ast_free_list(args);
                                return NULL;
                            }
                        }
                    }

                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(name);
                        free(member_name);
                        ast_free_list(args);
                        return NULL;
                    }

                    free(name);
                    return ast_ex_func_call(member_name, false, args);

                } else {
                    free(name);
                    Ast *getter_call = ast_ex_func_call(member_name, false, NULL);
                    getter_call->ast.ex_func_call.isGetter = true;
                    return ast_ex_func_call(member_name, false, NULL);
                }
            }

            if (accept(p, TOKEN_LPAREN)) {
                AstList *args = NULL;

                if (current_type(p) != TOKEN_RPAREN) {
                    Ast *argument = parse_expression(p);
                    if (p->error) {
                        free(name);
                        ast_free(argument);
                        return NULL;
                    }
                    if (ast_list_append(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(name);
                        ast_free_list(args);
                        return NULL;
                    }

                    while (current_type(p) == TOKEN_COMMA) {
                        update_token(p);
                        Ast *nextArgument = parse_expression(p);
                        if (p->error) {
                            free(name);
                            ast_free_list(args);
                            return NULL;
                        }
                        if (ast_list_append(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(name);
                            ast_free(nextArgument);
                            ast_free_list(args);
                            return NULL;
                        }
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(name);
                    ast_free_list(args);
                    return NULL;
                }

                return ast_ex_func_call(name, false, args);
            }

            if (scope_find_any(p, name)) {
                for (Symbol *s = p->symbolTable.symbols; s != NULL; s = s->next) {
                    if (strcmp(s->name, name) == 0) {
                        // s->name, s->symType, s->depth, s->functionDepth);
                    }
                }

                int d = find_var_depth(p, name);

                if (d < 0) {
                    Symbol *sym = find_symbol(p, name);
                    d = sym ? sym->depth : 0;
                }

                return ast_ex_id(name, d);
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
                Ast *getter_call = ast_ex_func_call(name, false, NULL);
                getter_call->ast.ex_func_call.isGetter = true;
                return getter_call;
            }

            return ast_ex_func_call(name, false, NULL);
        }

        case TOKEN_GID: {
            if (p->currentToken.content.ident == NULL) {
                p->error = SYNTACTIC_ERROR;
                return NULL;
            }

            char *gid_name = p->currentToken.content.ident;
            p->currentToken.content.ident = NULL;
            update_token(p);

            if (current_type(p) == TOKEN_DOT) {
                update_token(p);

                if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
                    p->error = SYNTACTIC_ERROR;
                    free(gid_name);
                    return NULL;
                }

                char *member_name = p->currentToken.content.ident;
                p->currentToken.content.ident = NULL;
                update_token(p);

                if (accept(p, TOKEN_LPAREN)) {
                    AstList *args = NULL;

                    if (current_type(p) != TOKEN_RPAREN) {
                        Ast *argument = parse_expression(p);
                        if (p->error) {
                            free(gid_name);
                            free(member_name);
                            ast_free(argument);
                            return NULL;
                        }
                        if (ast_list_append(&args, argument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(gid_name);
                            free(member_name);
                            ast_free_list(args);
                            return NULL;
                        }

                        while (current_type(p) == TOKEN_COMMA) {
                            update_token(p);
                            Ast *nextArgument = parse_expression(p);
                            if (p->error) {
                                free(gid_name);
                                free(member_name);
                                ast_free_list(args);
                                return NULL;
                            }
                            if (ast_list_append(&args, nextArgument) == NULL) {
                                p->error = INTERNAL_ERROR;
                                free(gid_name);
                                free(member_name);
                                ast_free(nextArgument);
                                ast_free_list(args);
                                return NULL;
                            }
                        }
                    }

                    expect(p, TOKEN_RPAREN);
                    if (p->error) {
                        free(gid_name);
                        free(member_name);
                        ast_free_list(args);
                        return NULL;
                    }

                    free(gid_name);
                    return ast_ex_func_call(member_name, false, args);

                } else {
                    free(gid_name);
                    Ast *getter_call = ast_ex_func_call(member_name, false, NULL);
                    getter_call->ast.ex_func_call.isGetter = true;
                    return getter_call;
                }
            }

            if (accept(p, TOKEN_LPAREN)) {
                AstList *args = NULL;

                if (current_type(p) != TOKEN_RPAREN) {
                    Ast *argument = parse_expression(p);
                    if (p->error) {
                        free(gid_name);
                        ast_free(argument);
                        return NULL;
                    }
                    if (ast_list_append(&args, argument) == NULL) {
                        p->error = INTERNAL_ERROR;
                        free(gid_name);
                        ast_free_list(args);
                        return NULL;
                    }

                    while (current_type(p) == TOKEN_COMMA) {
                        update_token(p);
                        Ast *nextArgument = parse_expression(p);
                        if (p->error) {
                            free(gid_name);
                            ast_free_list(args);
                            return NULL;
                        }
                        if (ast_list_append(&args, nextArgument) == NULL) {
                            p->error = INTERNAL_ERROR;
                            free(gid_name);
                            ast_free(nextArgument);
                            ast_free_list(args);
                            return NULL;
                        }
                    }
                }

                expect(p, TOKEN_RPAREN);
                if (p->error) {
                    free(gid_name);
                    ast_free_list(args);
                    return NULL;
                }

                return ast_ex_func_call(gid_name, true, args);
            }

            if (!global_has_var(p, gid_name)) {
                global_add_var(p, gid_name);
            }
            return ast_ex_gid(gid_name);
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
        TokenType tt = current_type(p);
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
                Ast *node = parse_primary(p);
                if (!node) {
                    psa_free(&stack);
                    return NULL;
                }
                psa_push_nonterm(&stack, node);
            } else {
                Token t = p->currentToken;
                last_token = t.type;  
                update_token(p);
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
static Ast *parse_expression(Parser *p) {
    Ast *a = psa_parse_expression(p);
    if (!a) {
        return NULL;
    }

    if (current_type(p) == TOKEN_QUESTION) {
        update_token(p);

        Ast *true_expr = parse_expression(p);
        if (!true_expr) {
            return NULL;
        }

        expect(p, TOKEN_COLON);
        if (p->error) {
            return NULL;
        }

        Ast *false_expr = parse_expression(p);
        if (!false_expr) {
            return NULL;
        }

        Ast *tern = ast_ex_ternary(a, true_expr, false_expr);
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
static Ast *parse_ifj_call(Parser *p) {
    expect(p, TOKEN_DOT);
    if (p->error) return NULL;

    // metoda
    if (current_type(p) != TOKEN_ID || !p->currentToken.content.ident) {
        p->error = SYNTACTIC_ERROR;
        return NULL;
    }

    char *method_name = p->currentToken.content.ident;
    p->currentToken.content.ident = NULL;
    update_token(p);

    expect(p, TOKEN_LPAREN);
    if (p->error) {
        free(method_name);
        return NULL;
    }

    AstList *args = NULL;
    int argCount = 0;

    // parametre
    if (current_type(p) != TOKEN_RPAREN) {
        Ast *argument = parse_expression(p);

        if (p->error) {
            free(method_name);
            ast_free(argument);
            return NULL;
        }

        if (ast_list_append(&args, argument) == NULL) {
            p->error = INTERNAL_ERROR;
            free(method_name);
            ast_free(argument);
            ast_free_list(args);
            return NULL;
        }
        argCount++;

        while (accept(p, TOKEN_COMMA)) {
            Ast *nextArgument = parse_expression(p);
            if (p->error) {
                free(method_name);
                ast_free_list(args);
                return NULL;
            }

            if (ast_list_append(&args, nextArgument) == NULL) {
                p->error = INTERNAL_ERROR;
                free(method_name);
                ast_free(nextArgument);
                ast_free_list(args);
                return NULL;
            }
            argCount++;
        }
    }

    expect(p, TOKEN_RPAREN);
    if (p->error) {
        free(method_name);
        ast_free_list(args);
        return NULL;
    }

    char *fullName;
    if (func_asprintf(&fullName, "Ifj.%s", method_name) == -1) {
        p->error = INTERNAL_ERROR;
        free(method_name);
        ast_free_list(args);
        return NULL;
    }

    Symbol *func_symbol = NULL;
    Symbol *current_sym = p->symbolTable.symbols;
    while (current_sym != NULL) {
        if (current_sym->symType == SYM_BUILTIN && strcmp(current_sym->name, fullName) == 0) {
            func_symbol = current_sym;
            break;
        }
        current_sym = current_sym->next;
    }

    if (!func_symbol) {
        p->error = SEM_UNDEFINED_ERROR;
        free(method_name);
        free(fullName);
        ast_free_list(args);
        return NULL;
    }

    if (func_symbol->paramCount != argCount) {
        p->error = STATIC_SEM_PARAM_ERROR;
        free(method_name);
        free(fullName);
        ast_free_list(args);
        return NULL;
    }

    Ast *result = ast_ex_func_call(fullName, false, args);

    if (!result) {
        p->error = INTERNAL_ERROR;
        free(method_name);
        free(fullName);
        ast_free_list(args);
        return NULL;
    }

    free(method_name);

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
static Ast *parse_type_literal(Parser *p) {
    switch (current_type(p)) {
        case TOKEN_KW_NUM: {
            update_token(p);
            return ast_ex_type(TYPE_NUM);
        }
        case TOKEN_KW_STRING_T: {
            update_token(p);
            return ast_ex_type(TYPE_STRING);
        }
        case TOKEN_KW_NULL_T: {
            update_token(p);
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
void parser_init(Parser *p) {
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
    init_symbol_table(p);
    init_builtin_functions(p);
}

/**
* @brief Uvolni pamat struktury Parser
*
* @param p Ukazovatel na strukturu Parser
*/
void parser_free(Parser *p) {
    if (p == NULL) return;
    token_free(&p->currentToken);

    while (p->scopeTop != NULL) {
        scope_pop(p);
    }

    if (p->funcTable) {
        htab_free(p->funcTable);
        p->funcTable = NULL;
    }

    if (p->globalVars) {
        htab_free(p->globalVars);
        p->globalVars = NULL;
    }

    ast_free(p->root);
    p->root = NULL;

    free_symbol_table(p);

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

    if (update_token(p) != NO_ERROR) return p->error;

    parse_prolog(p);
    if (p->error) return p->error;

    scope_push(p);
    if (p->error) return p->error;

    parse_class(p);
    if (p->error) return p->error;

    while (current_type(p) == TOKEN_EOL) {
        update_token(p);
    }

    if (current_type(p) != TOKEN_EOF) {
        return SYNTACTIC_ERROR;
    }

    scope_pop(p);

    if (!p->sawMain) {
        return SEM_UNDEFINED_ERROR;
    }

    // Kontrola všetkých volaní funkcií
    error_code sem_result = check_all_function_calls(p);
    if (sem_result != NO_ERROR) {
        return sem_result;
    }

    return NO_ERROR;
}
