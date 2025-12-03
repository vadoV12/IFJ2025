// - - - ------------------- codegen.h -------------------- - - -
// Projekt: Implementacia generatoru kodu
// Autor: Andrej Vadovsky (xvadova00)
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
#include "utils.h"

/**
 * @brief Hlavny vstupny bod pre generovanie IFJcode25 kodu
 * 
 * @param root Koren AST stromu (AST_PROGRAM)
 * @param parser Parser obsahujuci informacie o globalnych premennych
 */
void generate_code(Ast *root, Parser *parser);

/**
 * @brief Generuje IFJcode25 pre funkciu (standardnu, getter alebo setter)
 * 
 * @param func AST uzol reprezentujuci funkciu (AST_FUNC, AST_GETTER alebo AST_SETTER)
 */
void code_gen_function(Ast *func);

/**
 * @brief Generuje IFJcode25 pre jednotlive prikazy
 * 
 * @param statement AST uzol reprezentujuci prikaz
 */
void code_gen_statements(Ast *statement);

/**
 * @brief Generuje kod pre blok prikazov
 * 
 * @param block AST uzol typu AST_BLOCK
 */
void code_gen_block(Ast *block);

/**
 * @brief Generuje IFJcode25 pre vyrazy
 * 
 * @param expression AST uzol reprezentujuci vyraz
 */
void code_gen_expression(Ast *expression);

/**
 * @brief Generuje implementacie vstavanych Wren/IFJ funkcii
 * 
 * @details Generuje funkcie: write, read_str, read_num, floor, str,
 *          length, strcmp, substring, ord, chr
 */
void code_gen_wrenfunctions(void);

/**
 * @brief Deklaruje globalnu premennu v IFJcode25
 * 
 * @param pair Par z hashovacej tabulky obsahujuci info o premennej
 */
void code_gen_globalvar(htab_pair_t *pair);

/**
 * @brief Generuje kod pre parametre funkcie
 * 
 * @param params Linked list parametrov funkcie (AST_EX_ID uzly)
 */
void code_gen_params(AstList *params);

/**
 * @brief Premeni escape sekvencie v stringu na IFJcode25 format
 * 
 * @param expression AST uzol obsahujuci string hodnotu
 */
void escape_sequence(Ast *expression);

/**
 * @brief Konvertuje hexadecimalny znak na integer hodnotu
 * 
 * @param s Hexadecimalny znak ('0'-'9', 'a'-'f', 'A'-'F')
 * @return Integer hodnota (0-15) alebo -1 ak je znak neplatny
 */
int hex(char s);

/**
 * @brief Zvysuje pocitadlo pre generovanie unikatnych labelov
 * 
 * @return Inkrementovane pocitadlo
 */
unsigned long new_label_id(void);

#endif