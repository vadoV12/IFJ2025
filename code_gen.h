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
void code_gen_function(Ast *func);
void code_gen_statements(Ast *statements);
void code_gen_block(Ast *block);
void code_gen_expression(Ast *expression);
void code_gen_wrenfunctions();
void code_gen_globalvar(htab_pair_t *pair);
void code_gen_params(AstList *params);
void escape_sequence(Ast *expression);
int hex(char s);
unsigned long new_label_id();
unsigned long new_label_id2();
#endif 
