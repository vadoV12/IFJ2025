#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "scanner.h"
#include "code_gen.h"

// Jednotné ukončenie pri I/O chybách
static void fatal_io(const char *msg, const char *path) {
    if (path) fprintf(stderr, "Error: %s: %s\n", msg, path);
    else      fprintf(stderr, "Error: %s\n", msg);
    exit(1);
}

int main(int argc, char *argv[]) {
    int lex_only = 0;
    const char *path = NULL;

    // ---- Argumenty ---------------------------------------------------------
    if (argc == 3 && (!strcmp(argv[1], "--lex") || !strcmp(argv[1], "-l"))) {
        lex_only = 1;
        path = argv[2];
    } else if (argc == 2) {
        path = argv[1];
    } else {
        fprintf(stderr, "Usage:\n");
        fprintf(stderr, "  %s <input_file.ifj>\n", argv[0]);
        fprintf(stderr, "  %s --lex <input_file.ifj>   # iba lexovanie (debug výpis tokenov)\n", argv[0]);
        return 1;
    }

    // ---- Otvorenie vstupu --------------------------------------------------
    FILE *input = fopen(path, "r");
    if (!input) fatal_io("Cannot open file", path);

    // ---- Inicializácia skenera --------------------------------------------
    scanner_init(input);

    // ---- Režim iba lexer (debug) ------------------------------------------
    if (lex_only) {
        for (;;) {
            Token tk;
            error_code token_error = scanner_next(&tk, EOL_REQUIRED);
            if (token_error != NO_ERROR) {
                fprintf(stderr, "LEX ERROR: %s\n", scanner_last_error());
                token_free(&tk);
                scanner_deinit();
                fclose(input);
                // IFJ konvencia: lexikálna chyba -> kód 1 (alebo použite token_error ak to tak máte)
                return 1;
            }

            // ak chceš rozlišovať kľúčové slová
            if (tk.type == TOKEN_ID) {
                handle_keywords(&tk);
            }

            // debug výpis tokenu
            scanner_dbg_print(&tk, stdout);

            if (tk.type == TOKEN_EOF) {
                token_free(&tk);
                break;
            }
            token_free(&tk);
        }

        scanner_deinit();
        fclose(input);
        return 0;
    }

    // ---- Parsovanie + generovanie kódu ------------------------------------
    Parser parser;
    parserInit(&parser);

    error_code result = parse(&parser);
    if (result != NO_ERROR) {
        fprintf(stderr, "PARSE ERROR: %d\n", result);
        parserFree(&parser);
        scanner_deinit();
        fclose(input);
        return (int)result;
    }

    Ast *root = parser.root;
    generate_code(root, &parser);

    // ---- Upratovanie -------------------------------------------------------
    parserFree(&parser);
    scanner_deinit();
    fclose(input);

    return 0;
}
