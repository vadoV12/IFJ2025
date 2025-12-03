// - - - ----------- scanner.h -------------- - - -
// Projekt: Implementácia kompilátora pre jazyk IFJ25.
// Autor: Boris Nicolas Dráb (xdrabbo00)
//
// Hlavičkový súbor lexikálnej analýzy

#pragma once

#include <stdio.h>
#include <stddef.h>
#include "error.h"

// optional pre parser
typedef struct {
    size_t line;
    size_t col;
} SrcPos;

typedef enum {

    TOKEN_INVALID = -1,
    TOKEN_EOF = 0,
    TOKEN_EOL,

    // identifikátory a literaly
    TOKEN_ID,
    TOKEN_GID,
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_STRING,
    TOKEN_MLSTRING,

    // Kľúčové slová
    TOKEN_KW_CLASS,
    TOKEN_KW_IF,
    TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_RETURN,
    TOKEN_KW_VAR,
    TOKEN_KW_IS,
    TOKEN_KW_NULL,
    TOKEN_KW_TRUE,
    TOKEN_KW_FALSE,
    TOKEN_KW_IFJ,
    TOKEN_KW_STATIC,
    TOKEN_KW_NUM,
    TOKEN_KW_STRING_T,
    TOKEN_KW_NULL_T,
    TOKEN_KW_IMPORT,
    TOKEN_KW_FOR,

    // Operátory
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_ASSIGN,
    TOKEN_EQ,
    TOKEN_NEQ,
    TOKEN_LT,
    TOKEN_GT,
    TOKEN_LE,
    TOKEN_GE,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_QUESTION,
    TOKEN_COLON
} TokenType;

typedef enum { EOL_FORBIDDEN, EOL_OPTIONAL, EOL_REQUIRED } EOLRule;

typedef struct {
    TokenType type;
    SrcPos pos;
    union {
        char *ident;
        char *str_val;
        long long int_val;
        double float_val;
    } content;
} Token;

// Inicializácia lexikalnej analýzy
void scanner_init(FILE *in);

// Ukončenie lexikálnej analýzy
void scanner_deinit(void);

// error_code scanner_next(Token *out);

// Hlavná funkcia lexera - jeden request -> jeden token.
error_code scanner_next(Token *out);

// Uvoľní dynamický obsah tokenu
void token_free(Token *t);

const char *scanner_last_error(void);

// Debug vypis jedn. tokenu
// void print_token(const Token *t);

error_code handle_keywords(Token *out);

// Debug
const char *scanner_token_name(TokenType t);
void scanner_dbg_print(const Token *t, FILE *out);
