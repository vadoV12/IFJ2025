// - - - ----------- scanner.c -------------- - - -
// Projekt: Implementácia kompilátora pre jazyk IFJ25.
// Autor: Boris Nicolas Dráb (xdrabbo00)
//
// Implementácia lexikálnej analýzy ako deterministického FSM

#include "scanner.h"

#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>

static TokenType last_significant_token = TOKEN_INVALID;

static FILE *g_in = NULL;
static int g_first_token = 1;
static char g_last_err[128] = {0};

/**
 * @brief Inicializacia lexikalnej analyzy.
 * @param in Ukazatel na vstupny subor.
 */
void scanner_init(FILE *in) {
    if (in) {
        g_in = in;
    } else {
        g_in = stdin;
    }
    g_last_err[0] = '\0';
    last_significant_token = TOKEN_INVALID;  // Reset na začiatku skenovania
    g_first_token = 1;
}

/**
 * @brief Deinicializacia lexikalnej analyzy.
 */
void scanner_deinit(void) {
    g_in = NULL;
}

const char *scanner_last_error(void) {
    return g_last_err;
}

/**
 * @brief Uvolnenie pouziteho dynamicky alokovaneho obsahu tokenu.
 *
 * @param t Ukazatel na token, ktoreho obsah sa ma uvolnit.
 */
void token_free(Token *t) {
    if (t == NULL) {
        return;
    }
    switch (t->type) {
        case TOKEN_ID:
        case TOKEN_GID:
            free(t->content.ident);
            t->content.ident = NULL;
            break;

        case TOKEN_STRING:
        case TOKEN_MLSTRING:
            free(t->content.str_val);
            t->content.str_val = NULL;
            break;

        default:
            break;
    }
}

/**
 * @brief Stavy deterministickeho konecneho automatu scanneru.
 */
typedef enum {

    STATE_START,          // uvodný stav
    STATE_ID,             // identifikátor
    STATE_INT,            // celé číslo
    STATE_HEX,            // hexadecimálne číslo
    STATE_FLOAT,          // desatinné číslo
    STATE_EXPONENT,       // exponent
    STATE_STRING,         // reťazec
    STATE_MLSTRING,       // viacriadkový reťazec
    STATE_COMMENT_LINE,   // riadkový komentár
    STATE_COMMENT_BLOCK,  // blok. komentár

} ScannerState;

//- - - --------------------------------------------------------- DEBUG PRINT
//--------------------------------------------------------------------- - - -

const char *scanner_token_name(TokenType t) {
    switch (t) {
        case TOKEN_INVALID:
            return "INVALID";
        case TOKEN_EOF:
            return "EOF";
        case TOKEN_EOL:
            return "EOL";
        case TOKEN_ID:
            return "ID";
        case TOKEN_GID:
            return "GID";
        case TOKEN_INT:
            return "INT";
        case TOKEN_FLOAT:
            return "FLOAT";
        case TOKEN_STRING:
            return "STRING";
        case TOKEN_MLSTRING:
            return "MLSTRING";

        // keywords
        case TOKEN_KW_CLASS:
            return "KW_CLASS";
        case TOKEN_KW_IF:
            return "KW_IF";
        case TOKEN_KW_ELSE:
            return "KW_ELSE";
        case TOKEN_KW_WHILE:
            return "KW_WHILE";
        case TOKEN_KW_RETURN:
            return "KW_RETURN";
        case TOKEN_KW_VAR:
            return "KW_VAR";
        case TOKEN_KW_IS:
            return "KW_IS";
        case TOKEN_KW_NULL:
            return "KW_NULL";
        case TOKEN_KW_TRUE:
            return "KW_TRUE";
        case TOKEN_KW_FALSE:
            return "KW_FALSE";
        case TOKEN_KW_IFJ:
            return "KW_IFJ";
        case TOKEN_KW_STATIC:
            return "KW_STATIC";
        case TOKEN_KW_NUM:
            return "KW_NUM";
        case TOKEN_KW_STRING_T:
            return "KW_STRING";
        case TOKEN_KW_NULL_T:
            return "KW_NULL_T";
        case TOKEN_KW_IMPORT:
            return "KW_IMPORT";
        case TOKEN_KW_FOR:
            return "KW_FOR";

        // operatory
        case TOKEN_PLUS:
            return "PLUS";
        case TOKEN_MINUS:
            return "MINUS";
        case TOKEN_MUL:
            return "MUL";
        case TOKEN_DIV:
            return "DIV";
        case TOKEN_ASSIGN:
            return "ASSIGN";
        case TOKEN_EQ:
            return "EQ";
        case TOKEN_NEQ:
            return "NEQ";
        case TOKEN_LT:
            return "LT";
        case TOKEN_LE:
            return "LE";
        case TOKEN_GT:
            return "GT";
        case TOKEN_GE:
            return "GE";
        case TOKEN_LPAREN:
            return "LPAREN";
        case TOKEN_RPAREN:
            return "RPAREN";
        case TOKEN_LBRACE:
            return "LBRACE";
        case TOKEN_RBRACE:
            return "RBRACE";
        case TOKEN_COMMA:
            return "COMMA";
        case TOKEN_DOT:
            return "DOT";
        case TOKEN_QUESTION:
            return "QUESTION";
        case TOKEN_COLON:
            return "COLON";
        default:
            return "?";
    }
}

static void fprint_quoted(FILE *out, const char *s) {
    fputc('"', out);
    if (s) {
        const unsigned char *p = (const unsigned char *)s;
        for (; *p; ++p) {
            unsigned char c = *p;
            switch (c) {
                case '\\':
                    fputs("\\\\", out);
                    break;
                case '\"':
                    fputs("\\\"", out);
                    break;
                case '\n':
                    fputs("\\n", out);
                    break;
                case '\r':
                    fputs("\\r", out);
                    break;
                case '\t':
                    fputs("\\t", out);
                    break;
                default:
                    if (c < 32)
                        fprintf(out, "\\x%02X", c);
                    else
                        fputc(c, out);
            }
        }
    }
    fputc('"', out);
}

// DEBUG VYPIS
void scanner_dbg_print(const Token *t, FILE *out) {
    if (!t) return;
    if (!out) out = stdout;

    switch (t->type) {
        case TOKEN_ID:
        case TOKEN_GID:
            fprintf(out, "%s: ", scanner_token_name(t->type));
            fprint_quoted(out, t->content.ident ? t->content.ident : "");
            fputc('\n', out);
            return;

        case TOKEN_STRING:
        case TOKEN_MLSTRING:
            fprintf(out, "%s: ", scanner_token_name(t->type));
            fprint_quoted(out, t->content.str_val ? t->content.str_val : "");
            fputc('\n', out);
            return;

        case TOKEN_INT:
            fprintf(out, "INT: %lld\n", t->content.int_val);
            return;

        case TOKEN_FLOAT:
            fprintf(out, "FLOAT: %g\n", t->content.float_val);
            return;

        default:
            fprintf(out, "%s\n", scanner_token_name(t->type));
            return;
    }
}

//- -
//-------------------------------------------------------------------------------------------------------------------------------------
//- - -

// - - - ---- Dynamicky Buffer ----- - - -
typedef struct {
    char *data;       // dynamicky alokované pole znakov
    size_t length;    // akt. dĺžka obsahu
    size_t capacity;  // kapacita poľa

} lexeme_buffer;


/**
 * @brief Inicializacia bufferu pre aktualny lexem.
 *
 * Alokuje pamat s danou kapacitou
 *
 * @param buf Ukazatel na buffer.
 * @param cap Pociatocna kapacita.
 * @return 1 pri uspechu, 0 pri chybe alebo ak je buf NULL.
 */
int lexbuf_init(lexeme_buffer *buf, size_t cap) {
    if (buf == NULL) {
        return 0;
    }

    if (cap == 0) {
        cap = 16;
    }

    buf->data = (char *)malloc(cap);
    if (buf->data == NULL) {
        buf->length = buf->capacity = 0;
        return 0;
    }
    buf->length = 0;
    buf->capacity = cap;
    return 1;
}

/**
 * @brief Uvolnenie alokovanych prostriedkov bufferu.
 *
 * Uvolni pole znakov a vynuluje ukazatel, dlzku a kapacitu.
 *
 * @param buf Ukazatel na buffer.
 */
void lexbuf_free(lexeme_buffer *buf) {
    if (buf == NULL) {
        return;
    }

    free(buf->data);
    buf->data = NULL;
    buf->length = 0;
    buf->capacity = 0;
}

/**
 * @brief Vycistenie obsahu bufferu bez realokacie.
 *
 * Nastavi dlzku na 0, kapacita zostava zachovana.
 *
 * @param buf Ukazatel na buffer.
 */
void lexbuf_clear(lexeme_buffer *buf) {
    if (buf == NULL) {
        return;
    }

    buf->length = 0;
}

/**
 * @brief Prida znak do bufferu, pri potrebe zvacsi kapacitu.
 *
 * Ak je buffer plny, automaticky zdvojnasobi kapacitu.
 *
 * @param buf Ukazatel na buffer.
 * @param c   Znak, ktory sa ma pridat.
 * @return 1 pri uspechu, 0 pri chybe alokacie alebo ak je buf NULL.
 */
int lexbuf_push(lexeme_buffer *buf,
                char c) {
    if (buf == NULL) {
        return 0;
    }

    if (buf->length >= buf->capacity) {
        size_t newcap = buf->capacity ? buf->capacity * 2 : 16;
        char *lexeme_copy = (char *)realloc(buf->data, newcap);

        if (lexeme_copy == NULL) {
            return 0;
        }

        buf->data = lexeme_copy;
        buf->capacity = newcap;
    }
    buf->data[buf->length++] = c;
    return 1;
}

/**
 * @brief Vytvori kopiu obsahu bufferu ako retezec.
 *
 * Alokuje nove pole, skopiruje data a prida '\0'.
 *
 * @param buf Ukazatel na buffer.
 * @return Ukazatel na novy retezec, alebo NULL pri chybe.
 */
char *lexbuf_to_str(const lexeme_buffer *buf) {
    if (buf == NULL) {
        return NULL;
    }
    char *string = (char *)malloc(buf->length + 1);
    if (string == NULL) {
        return NULL;
    }
    memcpy(string, buf->data, buf->length);
    string[buf->length] = '\0';
    return string;
}
//--------------------------------------------------

// - - - ---- Prevodnik HEX na hodnotu ----- - - -
static int hex_digit_to_value(unsigned char curr_ch) {
    if (curr_ch >= '0' && curr_ch <= '9') {
        return (int)(curr_ch - '0');
    } else if (curr_ch >= 'A' && curr_ch <= 'F') {
        return 10 + (int)(curr_ch - 'A');
    } else if (curr_ch >= 'a' && curr_ch <= 'f') {
        return 10 + (int)(curr_ch - 'a');
    }
    exit(LEXICAL_ERROR);
}
//----------------------------------------------------

// - - - ----- ERROR Handling ----- - - -

error_code setting_type_of_token(Token *const current_token, TokenType new_type) {
    if (current_token == NULL) {
        return INTERNAL_ERROR;
    } 
    current_token->type = new_type;
    return NO_ERROR;
}

/**
 * @brief Zvaliduje desiatkovy integer literal v buffri.
 *
 * Kontroluje prazdny literal.
 * Pri lexikalnej chybe vola exit(LEXICAL_ERROR).
 *
 * @param out Ukazatel na vystupny token.
 * @param buf Ukazatel na lexeme_buffer s obsahom literalu.
 * @return NO_ERROR pri uspechu, INTERNAL_ERROR pri chybe alokacie.
 */
error_code set_int_from_buf(Token *out, const lexeme_buffer *buf) {
    if (!out || !buf) {
        return INTERNAL_ERROR;
    }
    if (buf->length == 0) {
        exit(LEXICAL_ERROR);
    }

    if (buf->data[0] == '0' && buf->length > 1) {
        exit(LEXICAL_ERROR);
    }

    char *lexeme_copy = lexbuf_to_str(buf);
    if (lexeme_copy == NULL) {
        return INTERNAL_ERROR;
    }

    for (size_t index = 0; index < buf->length; ++index) {
        if (!isdigit((unsigned char)buf->data[index])) {
            free(lexeme_copy);
            exit(LEXICAL_ERROR);
        }
    }

    errno = 0;
    char *end = NULL;
    long long val = strtoll(lexeme_copy, &end, 10);

    if (errno == ERANGE || end == lexeme_copy || *end != '\0' || val < 0) {
        free(lexeme_copy);
        exit(LEXICAL_ERROR);
    }

    out->type = TOKEN_INT;
    out->content.int_val = val;
    free(lexeme_copy);
    return NO_ERROR;
}

/**
 * @brief Zvaliduje float literal (pripadne s exponentom) z bufferu.
 *
 * Kontroluje pritomnost cislic, bodky alebo exponentu, spravny tvar.
 * Pri lexikalnej chybe vola exit(LEXICAL_ERROR).
 *
 * @param out Ukazatel na vystupny token.
 * @param buf Ukazatel na buffer s textom float literalu.
 * @return NO_ERROR pri uspechu, INTERNAL_ERROR pri chybe alokacie.
 */
error_code set_float_from_buf(Token *out, const lexeme_buffer *buf) {
    if (!out || !buf) {
        return INTERNAL_ERROR;
    }
    if (buf->length == 0) {
        exit(LEXICAL_ERROR);
    }

    char *lexeme_copy = lexbuf_to_str(buf);

    if (!lexeme_copy) {
        return INTERNAL_ERROR;
    }

    int has_digit = 0;  // Existencia aspon jednej číslice po . alebo e
    int has_point_or_exp = 0;

    for (size_t i = 0; i < buf->length; ++i) {
        unsigned char c = (unsigned char)buf->data[i];
        if (isdigit(c)) {
            has_digit = 1;
        }
        if (c == '.' || c == 'e' || c == 'E') {
            has_point_or_exp = 1;
        }
    }

    if (!has_digit || !has_point_or_exp) {
        free(lexeme_copy);
        exit(LEXICAL_ERROR);
    }

    const char *pos = lexeme_copy;  // Rozparsuj
    const char *start = pos;

    while (isdigit((unsigned char)*pos)) {  // Celočíselná časť
        pos++;
    }

    size_t int_len = (size_t)(pos - start);

    size_t frac_len = 0;

    if (*pos == '.') {  // Desatinná časť
        pos++;
        const char *frac_start = pos;

        while (isdigit((unsigned char)*pos)) {
            pos++;
        }

        frac_len = (size_t)(pos - frac_start);
    }

    if (int_len == 0 && frac_len == 0) {
        free(lexeme_copy);
        exit(LEXICAL_ERROR);
    }

    if (*pos == 'e' || *pos == 'E') {  // Exponent
        pos++;
        if (*pos == '+' || *pos == '-') {
            pos++;
        }

        size_t exp_digits = 0;

        while (isdigit((unsigned char)*pos)) {
            pos++;
            exp_digits++;
        }
        if (exp_digits == 0) {
            free(lexeme_copy);
            exit(LEXICAL_ERROR);
        }
    }

    if (*pos != '\0') {
        free(lexeme_copy);
        exit(LEXICAL_ERROR);
    }

    errno = 0;
    char *end = NULL;
    double val = strtod(lexeme_copy, &end);
    if (errno == ERANGE || end == lexeme_copy || *end != '\0') {
        free(lexeme_copy);
        exit(LEXICAL_ERROR);
    }

    out->type = TOKEN_FLOAT;
    out->content.float_val = val;
    free(lexeme_copy);
    return NO_ERROR;
}

/**
 * @brief Dekoduje obsah stringu z bufferu do tokenu.
 *
 * Pri neplatnom znaku alebo escape sekvencii vola exit(LEXICAL_ERROR).
 *
 * @param out Ukazatel na vystupny token.
 * @param buf Ukazatel na buffer s obsahom stringu.
 * @return NO_ERROR pri uspechu, INTERNAL_ERROR pri chybe alokacie.
 */
error_code set_string_from_buf(Token *out, const lexeme_buffer *buf) {
    if (out == NULL || buf == NULL) {
        return INTERNAL_ERROR;
    }

    const char *src = buf->data;
    size_t src_len = buf->length;

    char *decoded = (char *)malloc(src_len + 1);
    if (decoded == NULL) {
        return INTERNAL_ERROR;
    }

    size_t decoded_len = 0;
    for (size_t i = 0; i < src_len; ++i) {
        unsigned char c = (unsigned char)src[i];

        if (c != '\\') {
            if (c <= 31) {
                free(decoded);
                exit(LEXICAL_ERROR);
            }
            decoded[decoded_len++] = c;
            continue;
        }

        if (i + 1 >= src_len) {
            free(decoded);
            exit(LEXICAL_ERROR);
        }

        char escape_char = src[++i];

        switch (escape_char) {
            case '"':
                decoded[decoded_len++] = '\"';
                break;
            case '\\':
                decoded[decoded_len++] = '\\';
                break;
            case 'n':
                decoded[decoded_len++] = '\n';
                break;
            case 'r':
                decoded[decoded_len++] = '\r';
                break;
            case 't':
                decoded[decoded_len++] = '\t';
                break;

            case 'x': {  //   Dve hex číslice
                if (i + 2 >= src_len) {
                    free(decoded);
                    exit(LEXICAL_ERROR);
                }

                int upper4bits =
                    hex_digit_to_value((unsigned char)src[i + 1]);  // Získanie hodnôt z hexadecimálnych číslic
                int lower4bits = hex_digit_to_value((unsigned char)src[i + 2]);

                if (upper4bits < 0 || lower4bits < 0) {
                    free(decoded);
                    exit(LEXICAL_ERROR);
                }

                unsigned char byte = (unsigned char)((upper4bits << 4) | lower4bits);  // Zloženie dekódovaného bajtu
                if (byte > 127) {
                    free(decoded);
                    exit(LEXICAL_ERROR);
                }
                decoded[decoded_len++] = (char)byte;
                i += 2;
                break;
            }

            default:
                free(decoded);
                exit(LEXICAL_ERROR);
        }
    }

    decoded[decoded_len] = '\0';
    out->type = TOKEN_STRING;
    out->content.str_val = decoded;
    return NO_ERROR;
}

/**
 * @brief Z obsahu bufferu vytvori identifikator (ID alebo GID).
 *
 * Pri chybe vola exit(LEXICAL_ERROR).
 *
 * @param out Ukazatel na vystupny token.
 * @param buf Ukazatel na buffer s textom identifikatora.
 * @return NO_ERROR pri uspechu, INTERNAL_ERROR pri chybe alokacie.
 */
error_code set_identifier_from_buf(Token *out, const lexeme_buffer *buf) {
    if (out == NULL || buf == NULL) {
        return INTERNAL_ERROR;
    }
    if (buf->length == 0) {
        exit(LEXICAL_ERROR);
    }

    const char *lexeme_ptr = buf->data;
    size_t ident_len = buf->length;

    if (ident_len == 2 && lexeme_ptr[0] == '_' && lexeme_ptr[1] == '_') {  // Samotné "__" nie je platné
        exit(LEXICAL_ERROR);
    }

    if (ident_len >= 3 && lexeme_ptr[0] == '_' &&
        lexeme_ptr[1] == '_') {  // GID: "__" + to iste co pri ID ale (aspoň jeden znak po "__")
        for (size_t i = 2; i < ident_len; ++i) {
            unsigned char curr_ch = (unsigned char)lexeme_ptr[i];
            if (!(isalnum(curr_ch) || curr_ch == '_')) {
                exit(LEXICAL_ERROR);
            }
        }

        char *ident_str = lexbuf_to_str(buf);

        if (!ident_str) {
            return INTERNAL_ERROR;
        }
        out->type = TOKEN_GID;
        out->content.ident = ident_str;
        return NO_ERROR;
    }

    if (!isalpha((unsigned char)lexeme_ptr[0])) {  // ID: [A-Za-z_][A-Za-z0-9_]*
        exit(LEXICAL_ERROR);
    }
    for (size_t i = 1; i < ident_len; ++i) {
        unsigned char curr_ch = (unsigned char)lexeme_ptr[i];

        if (!(isalnum(curr_ch) || curr_ch == '_')) {
            exit(LEXICAL_ERROR);
        }
    }

    char *ident_str = lexbuf_to_str(buf);

    if (!ident_str) {
        return INTERNAL_ERROR;
    }
    out->type = TOKEN_ID;
    out->content.ident = ident_str;
    return NO_ERROR;
}

/**
 * @brief Osetrenie klucovych slov po nacitani identifikatora.
 *
 * Ak token typu TOKEN_ID zodpoveda niektoremu z klucovych slov,
 * pretypuje token a uvolni povodny retazec.
 *
 * @param out Ukazatel na token, ktory moze byt pretypovany.
 * @return NO_ERROR pri uspechu alebo ak nejde o keyword,
 *         INTERNAL_ERROR ak je out NULL.
 */
error_code handle_keywords(Token *out) {
    if (out == NULL) {
        return INTERNAL_ERROR;
    }

    if (out->type != TOKEN_ID || out->content.ident == NULL) {
        return NO_ERROR;
    }

    const char *ident_text = out->content.ident;

    if (strcmp(ident_text, "null") == 0) {
        free(out->content.ident);
        out->content.ident = NULL;
        out->type = TOKEN_KW_NULL;
        return NO_ERROR;
    }

    else if (strcmp(ident_text, "true") == 0) {
        free(out->content.ident);
        out->content.ident = NULL;
        out->type = TOKEN_KW_TRUE;
        return NO_ERROR;
    }

    else if (strcmp(ident_text, "false") == 0) {
        free(out->content.ident);
        out->content.ident = NULL;
        out->type = TOKEN_KW_FALSE;
        return NO_ERROR;
    }

    // ostatné keywords IFJ25
    else if (strcmp(ident_text, "class") == 0)
        out->type = TOKEN_KW_CLASS;
    else if (strcmp(ident_text, "if") == 0)
        out->type = TOKEN_KW_IF;
    else if (strcmp(ident_text, "else") == 0)
        out->type = TOKEN_KW_ELSE;
    else if (strcmp(ident_text, "while") == 0)
        out->type = TOKEN_KW_WHILE;
    else if (strcmp(ident_text, "return") == 0)
        out->type = TOKEN_KW_RETURN;
    else if (strcmp(ident_text, "var") == 0)
        out->type = TOKEN_KW_VAR;
    else if (strcmp(ident_text, "is") == 0)
        out->type = TOKEN_KW_IS;
    else if (strcmp(ident_text, "static") == 0)
        out->type = TOKEN_KW_STATIC;
    else if (strcmp(ident_text, "Ifj") == 0)
        out->type = TOKEN_KW_IFJ;
    else if (strcmp(ident_text, "Num") == 0)
        out->type = TOKEN_KW_NUM;
    else if (strcmp(ident_text, "String") == 0)
        out->type = TOKEN_KW_STRING_T;
    else if (strcmp(ident_text, "Null") == 0)
        out->type = TOKEN_KW_NULL_T;
    else if (strcmp(ident_text, "import") == 0)
        out->type = TOKEN_KW_IMPORT;  // Pre ->
    else if (strcmp(ident_text, "for") == 0)
        out->type = TOKEN_KW_FOR;  // "import ... for Ifj" - hlavička
    else
        return NO_ERROR;  // Nie je keyword ostáva IDENT

    free(out->content.ident);
    out->content.ident = NULL;
    return NO_ERROR;
}

/**
 * @brief Nacita dalsi token zo vstupu.
 *
 * Implementuje hlavnu lexikalnu analyzu
 * Pri lexikalnej chybe vola exit(LEXICAL_ERROR).
 *
 * @param out Ukazatel na vystupny token.
 * @return NO_ERROR pri uspechu, INTERNAL_ERROR pri pametovej chybe.
 */
error_code scanner_next(Token *out) {

    EOLRule rule = EOL_REQUIRED;  //  Pravidlo, či je nutné generovať TOKEN_EOL

    if (out == NULL) {
        return INTERNAL_ERROR;
    }
    if (g_in == NULL) {
        g_in = stdin;
    }

    out->type = TOKEN_INVALID;
    g_last_err[0] = '\0';

    lexeme_buffer buf;
    if (!lexbuf_init(&buf, 32)) {
        return INTERNAL_ERROR;
    }
    //------------------------------------------------------------------------------------------

    // - - - ---- FSM ----- - - -
    ScannerState state = STATE_START;
    int curr_ch = 0;
    int escaped = 0;     // Pre STRING
    int nest = 0;        // Pre blokové komentáre
    int hex_digits = 0;  // Pre HEX
    int has_dot = 0;     // Pre FLOAT
    int has_exp = 0;     // Pre FLOAT

    for (;;) {  // Hlavný cyklus lex. analýzy - čítame znaky a prechádzame do stavov FSM
        curr_ch = fgetc(g_in);

        switch (state) {
            case STATE_START:
                if (curr_ch == EOF) {
                    out->type = TOKEN_EOF;
                    last_significant_token = TOKEN_EOF;
                    lexbuf_free(&buf);
                    return NO_ERROR;
                }

                if (curr_ch == '\n') {  // EOL logika - prázdné riadky a viaceré \n za sebou sa zlejú podĺa EOL pravidla
                    if (g_first_token) {
                        g_first_token = 0;
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }
                        if (look != EOF) {
                            ungetc(look, g_in);
                        }
                        continue;
                    }

                    if (rule == EOL_REQUIRED) {
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }
                        if (look != EOF) {
                            ungetc(look, g_in);
                        }

                        out->type = TOKEN_EOL;
                        last_significant_token = TOKEN_EOL;
                        lexbuf_free(&buf);
                        return NO_ERROR;

                    } else {
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }

                        if (look != EOF) {
                            ungetc(look, g_in);
                        }

                        continue;
                    }
                }

                if (isspace((unsigned char)curr_ch)) {
                    continue;
                }

                if (isalpha((unsigned char)curr_ch) || curr_ch == '_') {  // ident/GID
                    lexbuf_clear(&buf);
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    state = STATE_ID;
                    continue;
                }

                if (isdigit((unsigned char)curr_ch)) {  // Čís: INT/HEX/prechod do FLOAT
                    lexbuf_clear(&buf);
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }

                    if (curr_ch == '0') {
                        int next_ch = fgetc(g_in);
                        if (next_ch == 'x' || next_ch == 'X') {
                            if (!lexbuf_push(&buf, (char)next_ch)) {  // 0x
                                lexbuf_free(&buf);
                                return INTERNAL_ERROR;
                            }
                            hex_digits = 0;
                            state = STATE_HEX;
                            continue;
                        } else {
                            if (next_ch != EOF) {
                                ungetc(next_ch, g_in);
                            }
                        }
                    }
                    state = STATE_INT;
                    continue;
                }

                if (curr_ch == '.') {  // Bodka: float zápis alebo len DOT (čislo nemôže začínať bodkou)
                    int next_ch = fgetc(g_in);
                    if (isdigit((unsigned char)next_ch)) {
                        lexbuf_free(&buf);
                        exit(LEXICAL_ERROR);
                    } else {
                        if (next_ch != EOF) {
                            ungetc(next_ch, g_in);
                        }
                        out->type = TOKEN_DOT;
                        last_significant_token = TOKEN_DOT;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                }

                if (curr_ch == '"') {  // String alebo MULTILINE STRING
                    int first_qoute = fgetc(g_in);

                    if (first_qoute == '"') {
                        int second_qoute = fgetc(g_in);

                        if (second_qoute == '"') {
                            lexbuf_clear(&buf);  // fprintf(stderr, "[DEBUG] MLSTRING\n");
                            state = STATE_MLSTRING;

                            int c = fgetc(g_in);
                            if (c != '\n' && c != '\r' && c != EOF) {
                                ungetc(c, g_in);
                            }
                            continue;

                        } else {
                            if (second_qoute != EOF) {
                                ungetc(second_qoute, g_in);
                            }

                            out->type = TOKEN_STRING;
                            out->content.str_val = (char *)malloc(1);
                            if (!out->content.str_val) {
                                lexbuf_clear(&buf);
                                return INTERNAL_ERROR;
                            }

                            out->content.str_val[0] = '\0';
                            last_significant_token = TOKEN_STRING;
                            g_first_token = 0;
                            lexbuf_free(&buf);
                            return NO_ERROR;
                        }
                    } else {
                        if (first_qoute != EOF) {
                            ungetc(first_qoute, g_in);
                        }
                        lexbuf_clear(&buf);
                        escaped = 0;
                        state = STATE_STRING;
                        continue;
                    }
                }

                if (curr_ch == '/') {  // Komentár / alebo operator /
                    int next_ch = fgetc(g_in);
                    if (next_ch == '/') {
                        state = STATE_COMMENT_LINE;
                        continue;
                    } else if (next_ch == '*') {
                        state = STATE_COMMENT_BLOCK;
                        nest = 1;
                        continue;
                    } else {
                        if (next_ch != EOF) {
                            ungetc(next_ch, g_in);
                        }
                        out->type = TOKEN_DIV;
                        last_significant_token = TOKEN_DIV;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                }

                if (curr_ch == '=') {  // Jednoz. / dvojz. operátory
                    int next_ch = fgetc(g_in);
                    if (next_ch == '=') {
                        out->type = TOKEN_EQ;
                        last_significant_token = TOKEN_EQ;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    out->type = TOKEN_ASSIGN;
                    last_significant_token = TOKEN_ASSIGN;
                    g_first_token = 0;
                    lexbuf_free(&buf);
                    return NO_ERROR;
                }

                if (curr_ch == '!') {
                    int next_ch = fgetc(g_in);
                    if (next_ch == '=') {
                        out->type = TOKEN_NEQ;
                        last_significant_token = TOKEN_NEQ;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }

                if (curr_ch == '<') {
                    int next_ch = fgetc(g_in);
                    if (next_ch == '=') {
                        out->type = TOKEN_LE;
                        last_significant_token = TOKEN_LE;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    out->type = TOKEN_LT;
                    last_significant_token = TOKEN_LT;
                    g_first_token = 0;
                    lexbuf_free(&buf);
                    return NO_ERROR;
                }

                if (curr_ch == '>') {
                    int next_ch = fgetc(g_in);
                    if (next_ch == '=') {
                        out->type = TOKEN_GE;
                        last_significant_token = TOKEN_GE;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    out->type = TOKEN_GT;
                    last_significant_token = TOKEN_GT;
                    g_first_token = 0;
                    lexbuf_free(&buf);
                    return NO_ERROR;
                }

                if (curr_ch == '&' || curr_ch == '|') {
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }

                // Jednoprvkové tokeny
                switch (curr_ch) {
                    case '+':
                        out->type = TOKEN_PLUS;
                        last_significant_token = TOKEN_PLUS;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '-':
                        out->type = TOKEN_MINUS;
                        last_significant_token = TOKEN_MINUS;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '*':
                        out->type = TOKEN_MUL;
                        last_significant_token = TOKEN_MUL;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '(':
                        out->type = TOKEN_LPAREN;
                        last_significant_token = TOKEN_LPAREN;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case ')':
                        out->type = TOKEN_RPAREN;
                        last_significant_token = TOKEN_RPAREN;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '{':
                        out->type = TOKEN_LBRACE;
                        last_significant_token = TOKEN_LBRACE;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '}':
                        out->type = TOKEN_RBRACE;
                        last_significant_token = TOKEN_RBRACE;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case ',':
                        out->type = TOKEN_COMMA;
                        last_significant_token = TOKEN_COMMA;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case '?':
                        out->type = TOKEN_QUESTION;
                        last_significant_token = TOKEN_QUESTION;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    case ':':
                        out->type = TOKEN_COLON;
                        last_significant_token = TOKEN_COLON;
                        g_first_token = 0;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    default:
                        out->type = TOKEN_INVALID;
                        lexbuf_free(&buf);
                        exit(LEXICAL_ERROR);
                }
                break;

            case STATE_ID: {
                if (isalnum((unsigned char)curr_ch) || curr_ch == '_') {
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    continue;
                }
                if (curr_ch != EOF) {
                    ungetc(curr_ch, g_in);
                }

                error_code status = set_identifier_from_buf(out, &buf);
                lexbuf_free(&buf);

                if (status != NO_ERROR) {
                    return status;
                }

                (void)handle_keywords(out);
                last_significant_token = out->type;  // ID alebo KW_*
                return NO_ERROR;
            }

            case STATE_INT: {
                if (isdigit((unsigned char)curr_ch)) {
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    continue;
                }
                if (curr_ch == '.') {
                    int next_ch = fgetc(g_in);
                    if (isdigit((unsigned char)next_ch)) {  // Ak nasleduje číslica, je to float
                        if (!lexbuf_push(&buf, '.')) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }
                        if (!lexbuf_push(&buf, (char)next_ch)) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }
                        state = STATE_FLOAT;
                        has_dot = 1;
                        continue;
                    } else {  // Ak nenasleduje číslica, bodka patrí ďalšiemu tokenu
                        if (next_ch != EOF) {
                            ungetc(next_ch, g_in);
                        }
                        if (curr_ch != EOF) {
                            ungetc(curr_ch, g_in);
                        }
                        // Ukončíme INT token
                        error_code status = set_int_from_buf(out, &buf);
                        lexbuf_free(&buf);
                        if (status == NO_ERROR) {
                            last_significant_token = out->type;
                            g_first_token = 0;
                        } else {
                            last_significant_token = TOKEN_INVALID;
                        }
                        return status;
                    }
                } else if (curr_ch == 'e' || curr_ch == 'E') {  // Exponenciálna časť
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    state = STATE_FLOAT;
                    has_exp = 1;
                    continue;
                }
                if (curr_ch != EOF) {
                    ungetc(curr_ch, g_in);
                }
                size_t lexeme_len = buf.length;
                if (buf.data[lexeme_len - 1] == 'e' || buf.data[lexeme_len - 1] == 'E') {  // Exponent bez číslice
                    lexbuf_free(&buf);
                    out->type = TOKEN_INVALID;
                    exit(LEXICAL_ERROR);
                }
                error_code status = set_int_from_buf(out, &buf);  // Zostavenie celého INT tokenu z bufferu
                lexbuf_free(&buf);
                if (status == NO_ERROR) {
                    last_significant_token = out->type;
                    g_first_token = 0;
                } else {
                    last_significant_token = TOKEN_INVALID;
                }
                return status;
            }

            case STATE_HEX: {  // Spracovanie hex. lietrálu po prefixe "0x"
                if (isxdigit((unsigned char)curr_ch)) {
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    hex_digits++;
                    continue;
                }

                if (hex_digits == 0) {
                    if (curr_ch != EOF) ungetc(curr_ch, g_in);
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);  // "0x" bez hex. časti
                }

                if (isalpha((unsigned char)curr_ch) || curr_ch == '_') {
                    if (curr_ch != EOF) {
                        ungetc(curr_ch, g_in);
                    }
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }

                if (curr_ch != EOF) {
                    ungetc(curr_ch, g_in);
                }
                char *lexeme_copy = lexbuf_to_str(&buf);

                if (!lexeme_copy) {
                    lexbuf_free(&buf);
                    return INTERNAL_ERROR;
                }

                errno = 0;
                char *end = NULL;
                long long int_value = strtoll(lexeme_copy, &end, 0);

                if (errno == ERANGE || end == lexeme_copy || *end != '\0' || int_value < 0) {
                    free(lexeme_copy);
                    lexbuf_free(&buf);
                    out->type = TOKEN_INVALID;
                    exit(LEXICAL_ERROR);
                }

                out->type = TOKEN_INT;
                out->content.int_val = int_value;
                free(lexeme_copy);
                lexbuf_free(&buf);
                last_significant_token = TOKEN_INT;
                g_first_token = 0;
                return NO_ERROR;
            }

            case STATE_FLOAT: {                          // Spracovanie desatinných čísel vrátane exponentu
                if (curr_ch == '+' || curr_ch == '-') {  // Špecifiká
                    size_t lexeme_len = buf.length;
                    if (lexeme_len > 0 &&
                        (buf.data[lexeme_len - 1] == 'e' || buf.data[lexeme_len - 1] == 'E')) {  // Exponent
                        if (!lexbuf_push(&buf, (char)curr_ch)) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }
                        continue;
                    } else {
                        if (curr_ch != EOF) {
                            ungetc(curr_ch, g_in);
                        }
                    }
                } else if (isdigit((unsigned char)curr_ch) || curr_ch == '.' || curr_ch == 'e' || curr_ch == 'E') {
                    if (curr_ch == '.') {
                        if (has_dot || has_exp) {  // Už máme bodku alebo exponent -> koniec floatu
                            if (curr_ch != EOF) ungetc(curr_ch, g_in);
                        } else {
                            if (!lexbuf_push(&buf, (char)curr_ch)) {
                                lexbuf_free(&buf);
                                return INTERNAL_ERROR;
                            }
                            has_dot = 1;
                            continue;
                        }
                    } else if (curr_ch == 'e' || curr_ch == 'E') {
                        if (has_exp) {
                            if (curr_ch != EOF) ungetc(curr_ch, g_in);
                        } else {
                            if (!lexbuf_push(&buf, (char)curr_ch)) {
                                lexbuf_free(&buf);
                                return INTERNAL_ERROR;
                            }
                            has_exp = 1;
                            continue;
                        }
                    } else {
                        if (!lexbuf_push(&buf, (char)curr_ch)) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }
                        continue;
                    }
                } else {
                    if (curr_ch != EOF) {
                        ungetc(curr_ch, g_in);
                    }
                }

                error_code status = set_float_from_buf(out, &buf);  // Ukonči a validuj ako float
                lexbuf_free(&buf);
                if (status != NO_ERROR) {
                    out->type = TOKEN_INVALID;
                    last_significant_token = TOKEN_INVALID;
                    return status;
                }
                last_significant_token = TOKEN_FLOAT;
                g_first_token = 0;
                return NO_ERROR;
            }

            case STATE_STRING: {  // Spracovanie klasického stringu, kontrola neplatného konca
                if (curr_ch == EOF || curr_ch == '\n') {
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }
                if (escaped == 0 && curr_ch == '"') {
                    error_code status = set_string_from_buf(out, &buf);
                    lexbuf_free(&buf);
                    if (status != NO_ERROR) {
                        out->type = TOKEN_INVALID;
                        last_significant_token = TOKEN_INVALID;
                        return status;
                    }
                    last_significant_token = TOKEN_STRING;
                    g_first_token = 0;
                    return NO_ERROR;
                }
                if (!lexbuf_push(&buf, (char)curr_ch)) {
                    lexbuf_free(&buf);
                    return INTERNAL_ERROR;
                }
                escaped = (!escaped && curr_ch == '\\') ? 1 : 0;
                continue;
            }

            case STATE_MLSTRING: {     // Multiline string - čítame až do ukončujúcej sekvencie """",
                if (curr_ch == EOF) {  // inak sa úvodzovky pridávaju do bufferu
                    out->type = TOKEN_INVALID;
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }

                if (curr_ch != '"') {
                    if (!lexbuf_push(&buf, (char)curr_ch)) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    continue;
                }

                int ending_control1 = fgetc(g_in);  // Úroveň vnorenia
                if (ending_control1 == '"') {
                    int ending_control2 = fgetc(g_in);  // Druhá úroveň vnorenia
                    if (ending_control2 == '"') {
                        if (buf.length > 0 && buf.data[buf.length - 1] == '\n') {
                            buf.length -= 1;
                            buf.data[buf.length] = '\0';
                        }

                        char *final_text = lexbuf_to_str(&buf);
                        if (!final_text) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }

                        out->type = TOKEN_STRING;
                        out->content.str_val = final_text;
                        last_significant_token = TOKEN_STRING;
                        g_first_token = 0;

                        lexbuf_free(&buf);
                        return NO_ERROR;
                    } else {
                        if (ending_control2 != EOF) {
                            ungetc(ending_control2, g_in);
                        }

                        if (!lexbuf_push(&buf, '"') || !lexbuf_push(&buf, '"')) {
                            lexbuf_free(&buf);
                            return INTERNAL_ERROR;
                        }
                        continue;
                    }
                } else {
                    if (ending_control1 != EOF) {
                        ungetc(ending_control1, g_in);
                    }

                    if (!lexbuf_push(&buf, '"')) {
                        lexbuf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                    continue;
                }
            }

            case STATE_COMMENT_LINE: {  // Komentár čítaj až po koniec riadku
                if (curr_ch == EOF) {
                    out->type = TOKEN_EOF;
                    last_significant_token = TOKEN_EOF;
                    lexbuf_free(&buf);
                    return NO_ERROR;
                }

                if (curr_ch == '\n') {  // Znak nového riadku
                    if (g_first_token) {
                        g_first_token = 0;
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }
                        if (look != EOF) {
                            ungetc(look, g_in);
                        }
                        state = STATE_START;
                        continue;
                    }

                    if (rule == EOL_REQUIRED) {  // Normálne spracovanie EOL
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }
                        if (look != EOF) {
                            ungetc(look, g_in);
                        }

                        out->type = TOKEN_EOL;
                        last_significant_token = TOKEN_EOL;
                        lexbuf_free(&buf);
                        return NO_ERROR;
                    } else {
                        int look = fgetc(g_in);
                        while (look == '\n') {
                            look = fgetc(g_in);
                        }
                        if (look != EOF) {
                            ungetc(look, g_in);
                        }

                        state = STATE_START;
                        continue;
                    }
                }
                continue;
            }

            case STATE_COMMENT_BLOCK: {  // Blokový komentár - podporuje vnorenie cez počítadlo 'nest'
                if (curr_ch == EOF) {
                    out->type = TOKEN_INVALID;  // Neukončený blokový komentár
                    lexbuf_free(&buf);
                    exit(LEXICAL_ERROR);
                }

                if (curr_ch == '/') {
                    int next_ch = fgetc(g_in);
                    if (next_ch == '*') {
                        nest++;  // Vnorenie
                        continue;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    continue;  // Pokračuj v čítaní komentára
                }

                if (curr_ch == '*') {
                    int next_ch = fgetc(g_in);
                    if (next_ch == '/') {
                        nest--;  // Koniec úrovne
                        if (nest == 0) {
                            state = STATE_START;
                        }
                        continue;
                    }
                    if (next_ch != EOF) {
                        ungetc(next_ch, g_in);
                    }
                    continue;
                }

                continue;
            }

            default:
                out->type = TOKEN_INVALID;
                lexbuf_free(&buf);  // Uvoľníme dynamicky alokovaný obsah tokenu
                exit(LEXICAL_ERROR);
        }
    }
}
// ---------------------------------------------------------------------------------
