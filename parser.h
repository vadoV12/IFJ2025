// - - - ------------------- parser.h -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Ondrej Rohár (xroharo00)
//

#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "scanner.h"
#include "symtable.h"
#include "error.h"
#include "ast.h"

typedef struct {
	Token currentToken;
	htab_t *symTable;
	error_code error;
	Ast *root;
} Parser;

void parserInit (Parser *p);

void parserFree (Parser *p);

error_code parse (Parser *p);

#endif // PARSER_H