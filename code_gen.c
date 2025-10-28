// - - - ------------------- codegen.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Andrej Vadovsky (xvadova00)
//

#include "code_gen.h"

void code_gen_globalvar(htab_pair_t *pair){
    printf("DEFVAR GF@%s\n", pair->key);
    printf("MOVE GF@%s nil@nil\n", pair->key);        //zistit co to je za typ a dat mu hodnotu
}

void code_gen_wrenfunctions(){
    //write
    printf("LABEL write\n");
    printf("CREATEFRAME\n");        
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("WRITE LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read
    printf("LABEL readi\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result LF@var\n");
    printf("PUSHS LF@result");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //floor
    printf("LABEL floor\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@float\n");
    printf("POPS LF@float\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@float\n");
    printf("PUSHS LF@result");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //str
    printf("LABEL str\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //lenght
    printf("LABEL lenght\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result\n");
    printf("STRLEN LF@result LF@string\n");
    printf("PUSHS LF@result");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //substring
    printf("LABEL substring\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //strcmp
    printf("LABEL strcmp\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //ord           
    printf("LABEL ord\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //chr
    printf("LABEL chr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@int\n");
    printf("POPS LF@int\n");
    printf("DEFVAR LF@result\n");
    printf("INT2CHAR LF@result LF@float\n");
    printf("PUSHS LF@result");
    printf("POPFRAME\n");
    printf("RETURN\n\n");


}

void generate_code(Ast *root,Parser *parser){
    if(!root){
        return;
    }
    printf(".IFJcode25\n");
    printf("JUMP $main\n\n");

    code_gen_wrenfunctions();

    printf("DEFVAR GF@$tmp\n");
    printf("DEFVAR GF@$discard\n");

    htab_for_each(parser->globalVars,code_gen_globalvar);

    for(AstList *func_list=root->ast.program.functions;func_list!=NULL;func_list=func_list->next){
        code_gen_function(func_list->node);
    }

    printf("\nLABEL $main\n");  
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("CALL main\n");  
    printf("POPFRAME\n");
    printf("CLEARS\n");
    printf("EXIT int@0");               //dopisat chybovy vystup      
}

void code_gen_function(Ast *func){
    if(func==NULL){
        return;
    }
    printf("LABEL %s\n",func->ast.func.name);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    code_gen_params(func->ast.func.params);
    code_gen_block(func->ast.func.body);

    printf("PUSHS nil@nil\n");    
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void code_gen_params(AstList *params){
    if(params==NULL){
        return;
    }
    for(AstList *parameters=params;parameters!=NULL;parameters=parameters->next){
        if(parameters->node->type==AST_EX_ID){
            printf("DEFVAR LF@%s\n",parameters->node->ast.ex_id.name);
            printf("POPS LF@%s\n",parameters->node->ast.ex_id.name);
        }
    }
}

void code_gen_block(Ast *block){
    if(block==NULL){
        return;
    }

    for(AstList *statements_list=block->ast.block.statements;statements_list!=NULL;statements_list=statements_list->next){
        code_gen_statements(statements_list->node);
    }

}

void code_gen_statements(Ast *statements){
    if(statements==NULL)
    {
        return;
    }
    switch (statements->type){

    case AST_ST_ASSIGN:

        break;
    case AST_ST_IF:

        break;
    case AST_ST_RETURN:

        break;
    case AST_ST_VAR:

        break;
    case AST_ST_WHILE:

        break;
    case AST_ST_EX:
        code_gen_expression(statements->ast.st_ex.ex);
        break;
    
    default:
        break;
    }
}

void code_gen_expression(Ast *expression){
    if(expression==NULL)
    {
        return;
    }
    switch(expression->type){

    case AST_EX_BINOP:

        break;
    case AST_EX_BOOL:

        break;
    case AST_EX_FLOAT:

        break;
    case AST_EX_FUNC_CALL:

        break;
    case AST_EX_GID:

        break;
    case AST_EX_ID:
        break;
    case AST_EX_NULL:

        break;
    case AST_EX_NUM:

        break;
    case AST_EX_STRING:

        break;
    case AST_EX_TYPE:

        break;   
    default:
        break;

    }

}