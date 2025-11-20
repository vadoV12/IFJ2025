#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "scanner.h"
#include "code_gen.h"

int main(){
    FILE *input = stdin;

    scanner_init(input);

    // ---- Pars + code_gen ------------------------------------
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

    parserFree(&parser);
    scanner_deinit();
    fclose(input);

    return 0;
}
