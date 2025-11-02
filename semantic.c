// Semanticka analyza
// Auto Filip krajcovic ~ xkrajcf00

#include <stdio.h>
#include <string.h>
#include "semantic.h"
#include "ast.h"  

// Pomocná funkcia pre kontrolu jedného volania
SemanticError check_parameter_count(Parser *p, const char *funcName, int argCount) {
    Symbol *funcSymbol = NULL;
    Symbol *current = p->symbolTable.symbols;
    
    printf("DEBUG: Checking %s with %d args\n", funcName, argCount);
    
    while (current != NULL) {
        if ((current->symType == SYM_FUNCTION || current->symType == SYM_BUILTIN || 
             current->symType == SYM_GETTER || current->symType == SYM_SETTER) && 
            strcmp(current->name, funcName) == 0) {
            funcSymbol = current;
            break;
        }
        current = current->next;
    }

    if (funcSymbol == NULL) {
        printf("SEMANTIC: Undefined function '%s'\n", funcName);
        return SEM_UNDEFINED_SYMBOL;
    }

    printf("DEBUG: Found %s, expected %d params, got %d\n", 
           funcName, funcSymbol->paramCount, argCount);

    if (funcSymbol->paramCount != argCount) {
        printf("SEMANTIC: Parameter count mismatch for %s: expected %d, got %d\n", 
               funcName, funcSymbol->paramCount, argCount);
        return SEM_PARAM_COUNT_MISMATCH;
    }

    return SEM_CHECK_OK;
}

// Rekurzívna funkcia pre prechádzanie AST
static SemanticError check_ast_node(Parser *p, Ast *node) {
    if (node == NULL) return SEM_CHECK_OK;
    
    switch (node->type) {
        case AST_EX_FUNC_CALL: {
            // Spočítaj argumenty
            int argCount = 0;
            AstList *arg = node->ast.ex_func_call.args;
            while (arg != NULL) {
                argCount++;
                arg = arg->next;
            }
            
            // Skontroluj volanie
            SemanticError result = check_parameter_count(p, node->ast.ex_func_call.name, argCount);
            if (result != SEM_CHECK_OK) {
                semantic_print_error(result, node->ast.ex_func_call.name);
                return result;
            }
            break;
        }
        case AST_ST_EX:
          return check_ast_node(p, node->ast.st_ex.ex);
          break;
        
        case AST_BLOCK:
            // Rekurzívne skontroluj všetky statementy v blocku
            for (AstList *stmt = node->ast.block.statements; stmt != NULL; stmt = stmt->next) {
                SemanticError stmtResult = check_ast_node(p, stmt->node);
                if (stmtResult != SEM_CHECK_OK) return stmtResult;
            }
            break;
            
        case AST_FUNC:
            // Skontroluj telo funkcie
            return check_ast_node(p, node->ast.func.body);
            
        case AST_PROGRAM:
            // Skontroluj všetky funkcie v programe
            for (AstList *func = node->ast.program.functions; func != NULL; func = func->next) {
                SemanticError funcResult = check_ast_node(p, func->node);
                if (funcResult != SEM_CHECK_OK) return funcResult;
            }
            break;
            
        // Ďalšie AST typy podľa potreby
        case AST_ST_IF:
            check_ast_node(p, node->ast.st_if.condition);
            check_ast_node(p, node->ast.st_if.ifBlock);
            if (node->ast.st_if.elseBlock) {
                check_ast_node(p, node->ast.st_if.elseBlock);
            }
            break;
            
        case AST_ST_WHILE:
            check_ast_node(p, node->ast.st_while.condition);
            check_ast_node(p, node->ast.st_while.body);
            break;
            
        case AST_ST_RETURN:
            if (node->ast.st_return.ex) {
                check_ast_node(p, node->ast.st_return.ex);
            }
            break;
            
        case AST_ST_ASSIGN:
            check_ast_node(p, node->ast.st_assign.ex);
            break;
            
        case AST_EX_BINOP:
            check_ast_node(p, node->ast.ex_binop.left);
            check_ast_node(p, node->ast.ex_binop.right);
            break;
            
        default:
            // Ostatné typy nemajú poduzly na kontrolu
            break;
    }
    
    return SEM_CHECK_OK;
}

// Hlavná funkcia pre kontrolu všetkých volaní
SemanticError check_all_function_calls(Parser *p) {
    printf("SEMANTIC: Starting comprehensive function call analysis\n");
    
    if (p->root == NULL) {
        printf("SEMANTIC: No AST root found\n");
        return SEM_CHECK_OK;
    }
    
    SemanticError result = check_ast_node(p, p->root);
    
    if (result == SEM_CHECK_OK) {
        printf("SEMANTIC: All function calls checked successfully\n");
    } else {
        printf("SEMANTIC: Function call analysis failed\n");
    }
    
    return result;
}

void semantic_print_error(SemanticError error, const char *details) {
    switch (error) {
        case SEM_UNDEFINED_SYMBOL:
            fprintf(stderr, "Semantic Error: Undefined function '%s'\n", details);
            break;
        case SEM_PARAM_COUNT_MISMATCH:
            fprintf(stderr, "Semantic Error: Function '%s' - parameter count mismatch\n", details);
            break;
        default:
            fprintf(stderr, "Semantic Error: Unknown error\n");
    }
}
