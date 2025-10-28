// main.c — jednoduchý tester lexera (číta zo stdin)
#include <stdio.h>
#include <stdlib.h>
#include "scanner.h"
#include "parser.h"
#include "error.h"
#include "ast.h"
#include "code_gen.h"

// ak handle_keywords nie je v scanner.h:
error_code handle_keywords(Token *out);

int main(void) {
    scanner_init(stdin);
    Parser parser;
    parserInit(&parser);
    for (;;) {
        Token tk;
        error_code token_error = scanner_next(&tk);
        if (token_error != NO_ERROR) {
            fprintf(stderr, "LEX ERROR: %s\n", scanner_last_error());
            token_free(&tk);
            scanner_deinit();
            return token_error; // IFJ: lexikálna chyba -> návratový kód 1
        }

        // (voliteľné) ak chceš vidieť KW_* namiesto ID:
        if (tk.type == TOKEN_ID) {
            handle_keywords(&tk);
        }

        // Debug výpis tokenu (typ + relevantný obsah)
        scanner_dbg_print(&tk, stdout);

        if (tk.type == TOKEN_EOF) {
            token_free(&tk);
            break;
        }
        token_free(&tk);
    }
    error_code err=parse(&parser);
    if(err != NO_ERROR)
    {
        parserFree(&parser);
        return err;
    }
    Ast *root=parser.root;
    generate_code(root,&parser);

    scanner_deinit();
    parserFree(&parser);
    return 0;
}
