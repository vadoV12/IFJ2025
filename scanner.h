// scanner.h — IFJ25 (Wren subset) — len rozhranie

#pragma once

#include <stdio.h>
#include <stddef.h>
#include "error.h"

// BUDEME RIESIT AK JE TREBA PRE PARSER
typedef struct {
    size_t line;
    size_t col;
} SrcPos;

typedef enum {
    // špeciálne
    TOKEN_INVALID = -1,
    TOKEN_EOF = 0,
    TOKEN_EOL,

    // identifikátory a literály
    TOKEN_ID,         // [A-Za-z][A-Za-z0-9_]*
    TOKEN_GID,        // __[A-Za-z0-9_]+   (globálne)
    TOKEN_INT,        // 123  alebo 0x1A2b
    TOKEN_FLOAT,      // 1.2, 2e10, 3.4e-2, 12.34e+5
    TOKEN_STRING,     // "..." s escape
    TOKEN_MLSTRING,   // """...""" (multiline, bez escape, s orezaním okrajových WS)

    // kľúčové slová (case-sensitive)
    TOKEN_KW_CLASS,
    TOKEN_KW_IF, TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_RETURN,
    TOKEN_KW_VAR,
    TOKEN_KW_IS,
    TOKEN_KW_NULL,     // literál aj keyword
    TOKEN_KW_TRUE, TOKEN_KW_FALSE,
    TOKEN_KW_IFJ,      // Ifj (men. priestor)
    TOKEN_KW_STATIC,
    TOKEN_KW_NUM,      // typové slovo 'Num'
    TOKEN_KW_STRING_T, // typové slovo 'String'
    TOKEN_KW_NULL_T,   // typové slovo 'Null'
    TOKEN_KW_IMPORT, TOKEN_KW_FOR, // prolog: import "ifj25" for Ifj

    

    // operátory
    TOKEN_PLUS, TOKEN_MINUS, TOKEN_MUL, TOKEN_DIV,
    TOKEN_ASSIGN,      
    TOKEN_EQ, TOKEN_NEQ,   
    TOKEN_LT, TOKEN_GT, TOKEN_LE, TOKEN_GE,
    TOKEN_LPAREN, TOKEN_RPAREN,
    TOKEN_LBRACE, TOKEN_RBRACE,
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_QUESTION,
    TOKEN_COLON
} TokenType;

typedef enum {
    EOL_FORBIDDEN,
    EOL_OPTIONAL,
    EOL_REQUIRED
} EOLRule;


typedef struct {
    TokenType type;
    SrcPos    pos;       // BUDEME RIESIT AK JE TREBA PRE PARSER
    // obsah tokenu; použite len pole, ktoré dáva zmysel pre daný typ
    union {
        //char     *lexeme;   // pre T_ID/T_GID/T_STRING/T_MLSTRING (heap-alloc)
        char       *ident;
        char       *str_val;
        long long int_val;    // pre T_INT
        double    float_val;    // pre T_FLOAT
    }content;
} Token;

/* Inicializácia/ukončenie lexéra.
 * Ak zavoláte scanner_init(NULL), bude sa čítať zo stdin.
 */
void scanner_init(FILE *in);
void scanner_deinit(void);

/* Hlavná funkcia lexera - jedna výzva -> jeden token.
   Parser určuje politiku koncov riadkov cez EOLRule. */

//error_code scanner_next(Token *out);

error_code scanner_next(Token *out);

/* Uvoľní dynamické polia v tokene (len ak je to potrebné).
 * Volajte po spracovaní tokenu, najmä pre T_ID/T_GID/T_STRING/T_MLSTRING.
 */
void token_free(Token *t);

/* Text poslednej internej chyby lexéra (keď scanner_next vrátil T_INVALID/LEX_ERR). */
const char *scanner_last_error(void);

/* (Voliteľné) Debug výpis jedného tokenu. */
//void print_token(const Token *t);

error_code handle_keywords(Token *out);

/* Debug helpers – bezpečné mať vždy, nič netlačia pokiaľ ich nevoláš */
const char *scanner_token_name(TokenType t);
void scanner_dbg_print(const Token *t, FILE *out);

