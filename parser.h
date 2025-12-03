/**
* @file parser.h
* @brief Deklaracie a datove struktury syntaktickej analyzy pre jazyk IFJ25.
*
* @author Ondrej Rohar (xroharo00)
*/

#ifndef PARSER_H
#define PARSER_H
#include <stdbool.h>
#include "scanner.h"
#include "symtable.h"
#include "ast.h"

/**
* @brief Typ symbolu v tabulke symbolov
*/
typedef enum { SYM_VARIABLE, SYM_FUNCTION, SYM_PARAMETER, SYM_BUILTIN, SYM_GETTER, SYM_SETTER } SymbolType;

typedef AstTypeIs DataType;

/**
* @brief Polozka v tabulke symbolov
*
* Obsahuje:
* - nazov symbolu
* - typ symbolu
* - datový typ symbolu
* - priznak globalnej/lokálnej premennej
* - priznak statickej funkcie
* - počet parametrov funkcie
* - hlbku ramca
* - ukazovatel na AST uzol reprezentujuci definiciu symbolu
* - ukazovatel na dalsi symbol v tabulke
*/
typedef struct Symbol {
    char *name;
    SymbolType symType;
    DataType dataType;
    bool isGlobal;
    bool isStatic;
    int paramCount;
    int scopeLevel;
    struct Ast *definition;
    int depth;  // 0 = global
    int functionDepth;
    struct Symbol *next;
} Symbol;

/**
* @brief Tabulka symbolov pre jeden ramec
*/
typedef struct SymbolTable {
    Symbol *symbols;
    int count;
} SymbolTable;

typedef struct Scope Scope;

/**
* @brief Struktura reprezentujuca syntakticky analyzator
*
* Obsahuje:
* - currentToken: aktualny token zo skenera
* - root: koren AST
* - error: kod chyby
* - funcTable: hash tabulka pre deklarovane funkcie
* - globalVars: hash tabulka globalnych premennych
* - scopeTop: zasobnik scopov
* - allowIs: priznak, ci mozno pouzit operator "is"
* - sawMain: priznak, ci bola definovana funkcia main()
* - symbolTable: tabulka symbolov
* - functionDepth: aktualna hlbka vnoreni funkcii
* - scopeDepth: aktualna hlbka scopov
* - varDepth: hlbka deklaracii lokalnych premennych
*/
typedef struct Parser {
    Token currentToken;
    Ast *root;
    error_code error;
    htab_t *funcTable;
    htab_t *globalVars;
    Scope *scopeTop;
    bool allowIs;
    bool sawMain;
    SymbolTable symbolTable;
    int functionDepth;
    int scopeDepth;
    int varDepth;
} Parser;

void parser_init(Parser *p);

void parser_free(Parser *p);

error_code parse(Parser *p);

void print_symbol_table(Parser *p);

#endif
