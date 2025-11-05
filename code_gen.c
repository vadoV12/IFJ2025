// - - - ------------------- codegen.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Andrej Vadovsky (xvadova00)
//

#include "code_gen.h"

unsigned long int counter=0;

unsigned long new_label_id(){
    return counter++;
}

int hex(char s){
    if(s>='0' && s<='9'){
        s=s-'0';
        return s;
    }
    if(s>='a' && s<='f'){
        s=s-'a'+10;
        return s;
    }
    if(s>='A' && s<='F'){
        s=s-'A'+10;
        return s;
    }
    return -1;
}

void escape_sequence(Ast *expression){
    const char *name=expression->ast.ex_string.value;
    for(int i=0;name[i]!='\0';i++){
        if(name[i]=='\\'){
            i++;
            switch(name[i])
            {
                case('n'):
                    printf("\\010");
                    break;
                case('"'):
                    printf("\\034");
                    break;
                case('t'):
                    printf("\\009");
                    break;
                case('\\'):
                    printf("\\092");
                    break;
                case('r'):
                    printf("\\013");
                    break;
                case('x'):
                    if(name[i+1] && name[i+2]){
                        int h1=hex(name[i+1]);
                        int h2=hex(name[i+2]);
                        if(h1>=0 && h2>=0){
                            int val=h1*16+h2;
                            printf("\\%03d",val);
                        }
                        i=i+2;
                        break;
                    }
                    printf("\\092");
                    break;
                default:
                    printf("\\092%c",name[i]);
                    break;
            }
        }
        else{
            if(name[i]<=32 ||name[i]==35 ||name[i]==92)  
                printf("\\%03d",name[i]);
            else
                putchar(name[i]);
        }
    }
}

void code_gen_globalvar(htab_pair_t *pair){
    printf("DEFVAR GF@%s\n", pair->key);
    printf("MOVE GF@%s nil@nil\n", pair->key);       
}

void code_gen_wrenfunctions(){
    //write
    printf("LABEL Ifj_write\n");
    printf("CREATEFRAME\n");        
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("WRITE LF@var\n");
    printf("PUSHS nil@nil\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read_str
    printf("LABEL Ifj_read_str\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result string\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read_num
    printf("LABEL Ifj_read_num\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result float\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //floor
    printf("LABEL Ifj_floor\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@float\n");
    printf("POPS LF@float\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@float\n");
    printf("INT2FLOAT LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //str       
    printf("LABEL Ifj_str\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("DEFVAR LF@result\n");
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@value\n");

    printf("JUMPIFEQ str_null LF@type string@nil\n");
    printf("JUMPIFEQ str_string LF@type string@string\n");
    printf("JUMPIFEQ str_float LF@type string@float\n");
    printf("JUMPIFEQ str_bool LF@type string@bool\n");
    printf("JUMPIFEQ str_int LF@type string@int\n");
    printf("JUMP str_done\n");

    printf("LABEL str_null\n");
    printf("MOVE LF@result string@null\n");
    printf("JUMP str_done\n");

    printf("LABEL str_bool\n");
    printf("MOVE LF@result LF@value\n");
    printf("JUMP str_done\n");

    printf("LABEL str_string\n");
    printf("MOVE LF@result LF@value\n");
    printf("JUMP str_done\n");

    printf("LABEL str_int\n");
    printf("INT2STR LF@result LF@value\n");
    printf("JUMP str_done\n");

    printf("LABEL str_float\n");
    printf("DEFVAR LF@int_part\n");
    printf("FLOAT2INT LF@int_part LF@value\n");
    printf("INT2FLOAT LF@int_part LF@int_part\n");
    printf("JUMPIFEQ str_float_is_int LF@value LF@int_part\n");
    printf("FLOAT2STR LF@result LF@value\n");
    printf("JUMP str_done\n");

    printf("LABEL str_float_is_int\n");
    printf("FLOAT2INT LF@int_part LF@value\n");
    printf("INT2STR LF@result LF@int_part\n");

    printf("LABEL str_done\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //length
    printf("LABEL Ifj_length\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result\n");
    printf("STRLEN LF@result LF@string\n");
    printf("INT2FLOAT LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");   
    //strcmp
    printf("LABEL Ifj_strcmp\n");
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
    printf("JUMPIFNEQ strcmp_CONDITION2 LF@result2 LF@result1\n");
    printf("JUMPIFEQ  strcmp_ZERO LF@result1 int@0\n");
    printf("JUMPIFEQ  strcmp_ZERO LF@result2 int@0\n");

    printf("LABEL strcmp_LOOP\n");
    printf("GETCHAR LF@char1 LF@string LF@count\n");
    printf("GETCHAR LF@char2 LF@string2 LF@count\n");
    printf("JUMPIFNEQ strcmp_CONDITION LF@char1 LF@char2\n");
    printf("ADD LF@count LF@count int@1\n");
    printf("JUMPIFNEQ strcmp_LOOP LF@count LF@result1\n");
    printf("JUMP strcmp_ZERO\n");

    printf("LABEL strcmp_CONDITION\n");
    printf("LT LF@cond LF@char1 LF@char2\n");
    printf("JUMPIFEQ strcmp_MINUSONE LF@cond bool@true\n");
    printf("JUMP strcmp_ONE\n");

    printf("LABEL strcmp_CONDITION2\n");
    printf("LT LF@cond LF@result1 LF@result2\n");
    printf("JUMPIFEQ strcmp_MINUSONE LF@cond bool@true\n");
    printf("JUMP strcmp_ONE\n");

    printf("LABEL strcmp_MINUSONE\n");
    printf("MOVE LF@result3 float@-0x1p+0\n");   
    printf("JUMP strcmp_DONE\n");

    printf("LABEL strcmp_ONE\n");
    printf("MOVE LF@result3 float@0x1p+0\n");   
    printf("JUMP strcmp_DONE\n");

    printf("LABEL strcmp_ZERO\n");
    printf("MOVE LF@result3 float@0x0p+0\n");

    printf("LABEL strcmp_DONE\n");

    printf("PUSHS LF@result3\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //substring     
    printf("LABEL Ifj_substring\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@j_f\n");
    printf("POPS LF@j_f\n");
    printf("DEFVAR LF@i_f\n");
    printf("POPS LF@i_f\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@cond\n");
    printf("DEFVAR LF@result\n");
    printf("MOVE LF@result string@\n");

    printf("DEFVAR LF@i\n");
    printf("DEFVAR LF@j\n");
    printf("FLOAT2INT LF@i LF@i_f\n");
    printf("FLOAT2INT LF@j LF@j_f\n");

    printf("LT LF@cond LF@i int@0\n");
    printf("JUMPIFEQ substring_null LF@cond bool@true\n");

    printf("LT LF@cond LF@j int@0\n");
    printf("JUMPIFEQ substring_null LF@cond bool@true\n");

    printf("GT LF@cond LF@i LF@j\n");
    printf("JUMPIFEQ substring_null LF@cond bool@true\n");

    printf("DEFVAR LF@str_len\n");
    printf("STRLEN LF@str_len LF@string\n");
    printf("LT LF@cond LF@i LF@str_len\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ substring_null LF@cond bool@true\n");
    printf("GT LF@cond LF@j LF@str_len\n");
    printf("JUMPIFEQ substring_null LF@cond bool@true\n");

    printf("DEFVAR LF@count\n");
    printf("MOVE LF@count LF@i\n");
    printf("DEFVAR LF@char\n");

    printf("LABEL substring_loop\n");
    printf("LT LF@cond LF@count LF@j\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ substring_done LF@cond bool@true\n");
    printf("GETCHAR LF@char LF@string LF@count\n");
    printf("CONCAT LF@result LF@result LF@char\n");
    printf("ADD LF@count LF@count int@1\n");
    printf("JUMP substring_loop\n");

    printf("LABEL substring_null\n");
    printf("MOVE LF@result nil@nil\n");

    printf("LABEL substring_done\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //ord           
    printf("LABEL Ifj_ord\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@i\n");
    printf("POPS LF@i\n");
    printf("DEFVAR LF@string\n");
    printf("POPS LF@string\n");
    printf("DEFVAR LF@result\n");
    printf("DEFVAR LF@str_len\n");
    printf("STRLEN LF@str_len LF@string\n");
    printf("DEFVAR LF@cond\n");
    printf("DEFVAR LF@result2\n");

    printf("JUMPIFEQ ord_ERROR LF@str_len int@0\n");   
    printf("FLOAT2INT LF@result LF@i\n");          
    printf("LT LF@cond LF@result int@0\n");        
    printf("JUMPIFEQ ord_ERROR LF@cond bool@true\n");
    printf("LT LF@cond LF@result LF@str_len\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ ord_ERROR LF@cond bool@true\n");

    printf("STRI2INT LF@result2 LF@string LF@result\n");
    printf("INT2FLOAT LF@result2 LF@result2\n"); 
    printf("JUMP ord_DONE\n");

    printf("LABEL ord_ERROR\n");
    printf("MOVE LF@result2 float@0x0p+0\n");

    printf("LABEL ord_DONE\n");
    printf("PUSHS LF@result2\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //chr
    printf("LABEL Ifj_chr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@value\n");
    printf("INT2CHAR LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
}

void generate_code(Ast *root,Parser *parser){
    if(root==NULL){
        return;
    }
    printf(".IFJcode25\n");

    printf("DEFVAR GF@$tmp\n");
    printf("DEFVAR GF@$discard\n");
    
    printf("JUMP $main\n\n");

    code_gen_wrenfunctions();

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
    case AST_ST_IF:{
        unsigned long int count_if=new_label_id();
        printf("LABEL $if_start%lu\n",count_if);
        code_gen_expression(statements->ast.st_if.condition);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $if_else%lu\n",count_if);
        code_gen_block(statements->ast.st_if.ifBlock);
        printf("JUMP $if_end%lu\n",count_if);
        printf("LABEL $if_else%lu\n",count_if);
        if(statements->ast.st_if.elseBlock!=NULL)
        {
            code_gen_block(statements->ast.st_if.elseBlock);
        }
        printf("LABEL $if_end%lu\n",count_if);
        count_if++;
        break;
    }
    case AST_ST_RETURN:
        if(statements->ast.st_return.ex!=NULL){
            code_gen_expression(statements->ast.st_return.ex);
        }
        else{
            printf("PUSHS nil@nil\n");  
        }
        printf("POPFRAME\n");
        printf("RETURN\n");
        break;
    case AST_ST_VAR:
        printf("DEFVAR LF@%s\n",statements->ast.st_var.name);
        printf("MOVE LF@%s nil@nil\n",statements->ast.st_var.name); 
        break;
    case AST_ST_WHILE:{
        unsigned long int count_while=new_label_id();
        printf("LABEL $while_start%lu\n",count_while);
        code_gen_expression(statements->ast.st_while.condition);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $while_end%lu\n",count_while);
        code_gen_block(statements->ast.st_while.body);
        printf("JUMP $while_start%lu\n",count_while);
        printf("LABEL $while_end%lu\n",count_while);
        count_while++;
        break;
    }
    case AST_ST_EX:
        code_gen_expression(statements->ast.st_ex.ex);
        printf("DEFVAR LF@discard\n"); 
        printf("POPS GF@$discard\n");
        break;
    
    default:
        break;
    }
}

void code_gen_expression(Ast *expression){
    if(expression==NULL){
        return;
    }
    switch(expression->type){

    case AST_EX_BINOP:
        code_gen_expression(expression->ast.ex_binop.left);
        if(expression->ast.ex_binop.op==TOKEN_KW_IS)
        {
            printf("POPS GF@$tmp\n");
            printf("TYPE GF@$tmp GF@$tmp\n");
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
                printf("EXIT int@4");   // opravit
            }
            printf("PUSHS GF@$tmp\n");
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
            {
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("DEFVAR TF@op1\n");
                printf("DEFVAR TF@op2\n");
                printf("DEFVAR TF@type1\n");
                printf("DEFVAR TF@type2\n");
                printf("DEFVAR TF@res\n");

                printf("POPS TF@op2\n");  
                printf("POPS TF@op1\n");  


                printf("TYPE TF@type1 TF@op1\n");
                printf("TYPE TF@type2 TF@op2\n");

                printf("JUMPIFEQ $str_add%ld TF@type1 string@string\n",counter);

                printf("PUSHS TF@op1\n");
                printf("PUSHS TF@op2\n");
                printf("ADDS\n");
                printf("JUMP $plus_end%ld\n",counter);

                printf("LABEL $str_add%ld\n",counter);
                printf("CONCAT TF@res TF@op1 TF@op2\n");
                printf("PUSHS TF@res\n");

                printf("LABEL $plus_end%ld\n",counter);
                break;
            }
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
    case AST_EX_FUNC_CALL:{
        AstList *arguments=expression->ast.ex_func_call.args;
        for(;arguments!=NULL;arguments=arguments->next){
            code_gen_expression(arguments->node);
        }
        if(strncmp(expression->ast.ex_func_call.name,"Ifj.",4)==0){
            printf("CALL Ifj_%s\n",expression->ast.ex_func_call.name+4);
        }
        else{
        printf("CALL %s\n",expression->ast.ex_func_call.name);
        }
        break;
    }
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
        printf("PUSHS float@%a\n",expression->ast.ex_num.value);
        break;
    case AST_EX_STRING:
        printf("PUSHS string@");
        escape_sequence(expression);
        printf("\n");
        break;
    default:
        break;

    }

}
