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
    error_code err=parse(&parser);
    if(err != NO_ERROR)
    {
        fprintf(stderr,"Parse error: %d\n",err);
        parserFree(&parser);
        scanner_deinit();
        return err;
    }
    Ast *root=parser.root;
    generate_code(root,&parser);
    scanner_deinit();
    parserFree(&parser);
    return 0;
}
