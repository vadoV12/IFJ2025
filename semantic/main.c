#include <stdio.h>
#include <stdlib.h>
#include "parser.h"
#include "scanner.h"

void signal_handler(void) {
    printf("\n=== PROGRAM INTERRUPTED ===\n");
    exit(1);
}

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
    
    printf("=== IFJ25 Compiler Test ===\n");
    printf("Input file: %s\n", argv[1]);
    
    scanner_init(input);
    printf("Scanner initialized with file\n");
    
    Parser parser;
    parserInit(&parser);
    printf("Parser initialized\n");
    
    printf("Step 4: Starting parse function...\n");
    fflush(stdout);
    
    // Parsovanie (už obsahuje semantické kontroly)
    error_code result = parse(&parser);
    
    printf("Step 5: Parse function returned: %d\n", result);
    
    if (result != NO_ERROR) {
        fprintf(stderr, "Error: %d\n", result);
    } else {
        printf("✓ Compilation completed successfully!\n\n");
        
        // Výpis symbol table
        printSymbolTable(&parser);
    }
    
    // Čistenie
    parserFree(&parser);
    fclose(input);
    
    printf("Step 6: Cleanup completed\n");
    return result;
}
