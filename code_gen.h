// - - - ------------------- codegen.h -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Andrej Vadovsky (xvadova00)
//

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include <stdbool.h>
#include "scanner.h"
#include "parser.h"
#include "symtable.h"
#include "error.h"
#include "ast.h"

void generate_code(Ast *root,Parser *parser);

#endif 