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
    printf("LABEL Ifj.write\n");
    printf("CREATEFRAME\n");        
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("WRITE LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read
    printf("LABEL Ifj.readi\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result LF@var\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //floor
    printf("LABEL Ifj.floor\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@float\n");
    printf("POPS LF@float\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@float\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //str
    printf("LABEL Ifj.str\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@float\n");
    printf("POPS LF@float\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2STR LF@result LF@float\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //length
    printf("LABEL Ifj.length\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result\n");
    printf("STRLEN LF@result LF@string\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");   
    //strcmp
    printf("LABEL Ifj.strcmp\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@string2\n");
    printf("DEFVAR LF@cond\n");
    printf("DEFVAR LF@result1\n");
    printf("DEFVAR LF@result2\n");
    printf("POPS LF@string2\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result3\n");
    
    printf("STRLEN LF@result1 LF@string\n");
    printf("STRLEN LF@result2 LF@string2\n");
    printf("DEFVAR LF@count\n");
    printf("DEFVAR LF@char1\n");
    printf("DEFVAR LF@char2\n");
    printf("MOVE LF@count int@0\n");
    printf("JUMPIFNEQ CONDITION2 LF@result2 LF@result1\n");
    printf("JUMPIFEQ  ZERO LF@result1 int@0\n");
    printf("JUMPIFEQ  ZERO LF@result2 int@0\n");

    printf("LABEL LOOP\n");
    printf("GETCHAR LF@char1 LF@string LF@count\n");
    printf("GETCHAR LF@char2 LF@string2 LF@count\n");
    printf("JUMPIFNEQ CONDITION LF@char1 LF@char2\n");
    printf("ADD LF@count LF@count int@1\n");
    printf("JUMPIFNEQ LOOP LF@count LF@result1\n");
    printf("JUMP ZERO\n");

    printf("LABEL CONDITION\n");
    printf("LT LF@cond LF@char1 LF@char2\n");
    printf("JUMPIFEQ MINUSONE LF@cond bool@true\n");
    printf("JUMP ONE\n");

    printf("LABEL CONDITION2\n");
    printf("LT LF@cond LF@result1 LF@result2\n");
    printf("JUMPIFEQ MINUSONE LF@cond bool@true\n");
    printf("JUMP ONE\n");

    printf("LABEL MINUSONE\n");
    printf("MOVE LF@result3 int@-1\n");   
    printf("JUMP DONE\n");

    printf("LABEL ONE\n");
    printf("MOVE LF@result3 int@1\n");   
    printf("JUMP DONE\n");

    printf("LABEL ZERO\n");
    printf("MOVE LF@result3 int@0\n");

    printf("LABEL DONE\n");

    printf("PUSHS LF@result3\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //substring
    printf("LABEL Ifj.substring\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //ord           
    printf("LABEL Ifj.ord\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@char\n");
    printf("DEFVAR LF@i\n");
    printf("POPS LF@i\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result\n");
    printf("DEFVAR LF@result2\n");
    printf("STRLEN LF@result LF@string\n");
    printf("DEFVAR LF@cond\n");
    printf("LT LF@cond LF@result LF@i\n");
    printf("JUMPIFEQ ERROR LF@cond bool@true\n");
    printf("JUMPIFEQ ERROR LF@result int@0\n");
    printf("GETCHAR LF@char LF@string LF@i\n");
    printf("STRI2INT LF@result2 LF@string LF@i\n");
    printf("JUMP DONE\n");
    printf("LABEL ERROR\n");
    printf("MOVE LF@result2 int@0\n");
    printf("LABEL DONE\n");
    printf("PUSHS LF@result2\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //chr
    printf("LABEL Ifj.chr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@int\n");
    printf("POPS LF@int\n");
    printf("DEFVAR LF@result\n");
    printf("INT2CHAR LF@result LF@int\n");
    printf("PUSHS LF@result\n");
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
    printf("EXIT int@0\n");               //dopisat chybovy vystup      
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
        code_gen_expression(statements->ast.st_assign.ex);
        if(statements->ast.st_assign.name[0]=='_' && statements->ast.st_assign.name[1]=='_')
            printf("POPS GF@%s\n",statements->ast.st_assign.name);
        else
            printf("POPS LF@%s\n",statements->ast.st_assign.name);
        break;
    case AST_ST_IF:

        break;
    case AST_ST_RETURN:
        if(statements->ast.st_return.ex!=NULL)
        {
            code_gen_expression(statements->ast.st_return.ex);
        }
        else
        {
            printf("PUSHS nil@nil\n");
        }
        printf("POPFRAME\n");
        printf("RETURN\n");
        break;
    case AST_ST_VAR:
        printf("DEFVAR LF@%s\n",statements->ast.st_var.name);
        printf("MOVE LF@%s nil@nil\n",statements->ast.st_var.name); 
        break;
    case AST_ST_WHILE:

        break;
    case AST_ST_EX:
        code_gen_expression(statements->ast.st_ex.ex);
        printf("POPS GF@$discard\n");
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
        code_gen_expression(expression->ast.ex_binop.left);
        if(expression->ast.ex_binop.op==TOKEN_KW_IS)
        {
            printf("TYPE GF@$tmp\n");
            const char *type=NULL;
            if(expression->ast.ex_binop.right->type==AST_EX_TYPE){
                switch(expression->ast.ex_binop.right->ast.ex_type.type){
                    case(TYPE_NULL):
                        type="nil";
                        break;
                    case(TYPE_NUM):
                        type="float";
                        break;
                    case(TYPE_STRING):
                        type="string";
                        break;
                    default:
                        type="bool";
                        break;
                }

            }
            else{
                printf("EXIT 5");   // opravit
            }
            printf("PUSHS string@%s\n",type);
            printf("EQS\n");
            break;
        }
        code_gen_expression(expression->ast.ex_binop.right);
        switch(expression->ast.ex_binop.op){
            case TOKEN_MUL:
                printf("MULS\n");
                break;
            case TOKEN_PLUS:
                printf("ADDS\n");
                break;
            case TOKEN_MINUS:
                printf("SUBS\n");
                break;
            case TOKEN_DIV:
                printf("DIVS\n");
                break;
            case TOKEN_LT:
                printf("LTS\n");
                break;
            case TOKEN_GT:
                printf("GTS\n");
                break;
            case TOKEN_EQ:
                printf("EQS\n");
                break;
            case TOKEN_NEQ:
                printf("EQS\n");
                printf("NOTS\n");
                break;
            case TOKEN_GE:
                printf("LTS\n");
                printf("NOTS\n");
            break;
            case TOKEN_LE:
                printf("GTS\n");
                printf("NOTS\n");
            break;
        }
        break;
    case AST_EX_BOOL:
        if(expression->ast.ex_bool.value==true){
            printf("PUSHS bool@true\n");
        }
        else{
            printf("PUSHS bool@false\n");
        }
        break;
    case AST_EX_FUNC_CALL:
        AstList *arguments=expression->ast.ex_func_call.args;
        for(;arguments!=NULL;arguments=arguments->next){
            code_gen_expression(arguments->node);
        }
        printf("CALL %s\n",expression->ast.ex_func_call.name);
        break;
    case AST_EX_GID:
        printf("PUSHS GF@%s\n",expression->ast.ex_gid.name);
        break;
    case AST_EX_ID:
        printf("PUSHS LF@%s\n",expression->ast.ex_id.name);
        break;
    case AST_EX_NULL:
        printf("PUSHS nil@nil\n");
        break;
    case AST_EX_NUM:
        double value=expression->ast.ex_num.value;
        if(value==(long long)value)
            printf("PUSHS float@%lld\n",expression->ast.ex_num.value);
        else
            printf("PUSHS float@%a\n",expression->ast.ex_num.value);
        break;
    case AST_EX_STRING:
        printf("PUSHS string@%s\n",expression->ast.ex_string.value);
        break;
    default:
        break;

    }

}