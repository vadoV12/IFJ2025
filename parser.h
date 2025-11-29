// - - - ------------------- parser.h -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Ondrej Rohar (xroharo00)

#ifndef PARSER_H
#define PARSER_H
#include "ast.h"
#include "scanner.h"
#include "symtable.h"
#include <stdbool.h>

typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION,
    SYM_PARAMETER,
    SYM_BUILTIN,
    SYM_GETTER,
    SYM_SETTER
} SymbolType;

typedef AstTypeIs DataType;

typedef struct Symbol {
    char *name;
    SymbolType symType;
    DataType dataType;
    bool isGlobal;
    bool isStatic;
    int paramCount;
    int scopeLevel;
    struct Ast *definition;
    int depth; // 0 = global
    int functionDepth;
    struct Symbol *next;
} Symbol;

typedef struct SymbolTable {
    Symbol *symbols;
    int count;
} SymbolTable;

typedef struct Scope Scope;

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

void parserInit (Parser *p);

void parserFree (Parser *p);

error_code parse (Parser *p);

void printSymbolTable(Parser *p);

#endif
