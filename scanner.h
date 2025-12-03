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

/**
 * @brief Typy tokenov
 */
typedef enum {

    TOKEN_INVALID = -1,
    TOKEN_EOF = 0,
    TOKEN_EOL,

    // identifikatory a literaly
    TOKEN_ID,
    TOKEN_GID,
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_STRING,
    TOKEN_MLSTRING,

    // klucove slova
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

    // operatory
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

/**
 * @brief Pravidla pre generovanie TOKEN_EOL.
 */
typedef enum { EOL_FORBIDDEN, EOL_OPTIONAL, EOL_REQUIRED } EOLRule;

/**
 * @brief Struktura tokenu vratane pozicie a hodnoty.
 */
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

/**
 * @brief Inicializacia lexikalnej analyzy.
 *
 * @param in Vstupny subor alebo NULL.
 */
void scanner_init(FILE *in);

/**
 * @brief Ukoncenie lexilnej analyzy.
 *
 */
void scanner_deinit(void);

/**
 * @brief Hlavna funkcia lexera
 *
 * @param out Ukazatel na vystupny token.
 * @return error_code NO_ERROR pri usppechu, inak chybovy kod.
 */
error_code scanner_next(Token *out);

/**
 * @brief Uvolni dynamicky obsah tokenu.
 *
 * @param t Ukazatel na token, ktoreho obsah sa ma uvolnit.
 */
void token_free(Token *t);

const char *scanner_last_error(void);

// Debug vypis jedn. tokenu
// void print_token(const Token *t);

/**
 * @brief Rozpozna, ci token ID zodpoveda klucovemu slovu.
 *
 * @param out Token typu TOKEN_ID, ktorý sa má skontrolovať.
 * @return error_code NO_ERROR pri úspechu alebo ak nejde o keyword.
 */
error_code handle_keywords(Token *out);

// Debug
const char *scanner_token_name(TokenType t);
void scanner_dbg_print(const Token *t, FILE *out);
