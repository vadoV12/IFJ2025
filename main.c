#include <stdio.h>
#include <stdlib.h>
#include "parser.h"
#include "scanner.h"
#include "code_gen.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file.ifj>\n", argv[0]);
        return 1;
    }
    
    FILE *input = fopen(argv[1], "r");
    if (!input) {
        fprintf(stderr, "Error: Cannot open file %s\n", argv[1]);
        return 1;
    }
    
    scanner_init(input);
    
    Parser parser;
    parserInit(&parser);

    fflush(stdout);
    
    error_code result = parse(&parser);
    
    
    if (result != NO_ERROR) {
        fprintf(stderr, "Error: %d\n", result);
        return result;
    } 
    
    Ast *root=parser.root;
    generate_code(root,&parser);
    parserFree(&parser);
    fclose(input);
    
    return result;
}
