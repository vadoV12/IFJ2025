// - - - ------------------- parser.h -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Ondrej Roh�r (xroharo00)
//

#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "scanner.h"
#include "symtable.h"
#include "error.h"
#include "ast.h"

typedef struct htab htab_t;

typedef struct Scope {
	htab_t *locals;
	struct Scope *parent;
} Scope;

typedef struct {
	Token currentToken;
	htab_t *funcTable;
	htab_t *globalVars;
	Scope *scopeTop;
	error_code error;
	Ast *root;
	bool allowIs;
	bool sawMain;
} Parser;

void parserInit (Parser *p);

void parserFree (Parser *p);

error_code parse (Parser *p);

#endif
