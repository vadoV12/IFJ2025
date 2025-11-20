#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "scanner.h"
#include "code_gen.h"


int main(int argc, char *argv[]) {
    int lex_only = 0;
    const char *path = NULL;
    FILE *input = NULL;

    if (argc == 3 && (!strcmp(argv[1], "--lex") || !strcmp(argv[1], "-l"))) {
        lex_only = 1;
        path = argv[2];
    } else if (argc == 2) {
        path = argv[1];
    } else if (argc == 1) {
        path = NULL;
    } else {
        fprintf(stderr, "Usage:\n");
        fprintf(stderr, "  %s [input_file.ifj]        # číta zo súboru alebo stdin\n", argv[0]);
        fprintf(stderr, "  %s --lex <input_file.ifj>  # debug režim\n", argv[0]);
        return 1;
    }

    if (path != NULL) {
        input = fopen(path, "r");
        if (!input) {
            fprintf(stderr, "Error: Cannot open file: %s\n", path);
            return 1;
        }
    } else {
        input = stdin;
    }

    scanner_init(input);

    // ---- Režim iba lexer (debug) ------------------------------------------
    if (lex_only) {
        for (;;) {
            Token tk;
            error_code token_error = scanner_next(&tk);
            if (token_error != NO_ERROR) {
                fprintf(stderr, "LEX ERROR: %s\n", scanner_last_error());
                token_free(&tk);
                scanner_deinit();
                if (input != stdin && input != NULL) {  
                    fclose(input);
                }
                return 1;
            }

            if (tk.type == TOKEN_ID) {
                handle_keywords(&tk);
            }

            scanner_dbg_print(&tk, stdout);

            if (tk.type == TOKEN_EOF) {
                token_free(&tk);
                break;
            }
            token_free(&tk);
        }

        scanner_deinit();
        if (input != stdin && input != NULL) {  
            fclose(input);
        }
        return 0;
    }

    // ---- Pars + code_gen ------------------------------------
    Parser parser;
    parserInit(&parser);

    error_code result = parse(&parser);
    if (result != NO_ERROR) {
        fprintf(stderr, "PARSE ERROR: %d\n", result);
        parserFree(&parser);
        scanner_deinit();
        if (input != stdin && input != NULL) {  
            fclose(input);
        }
        return (int)result;
    }

    Ast *root = parser.root;
    generate_code(root, &parser);

    parserFree(&parser);
    scanner_deinit();
    if (input != stdin && input != NULL) {  
        fclose(input);
    }

    return 0;
}
