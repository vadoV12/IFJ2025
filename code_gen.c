// - - - ------------------- codegen.c -------------------- - - -
// Project: Implementation of a compiler for the IFJ25 language.
// Author: Andrej Vadovsky (xvadova00)
//

#include "code_gen.h"

unsigned long int __counter=0;

unsigned long new_label_id(){
    return __counter++;
}

static DefinedVarNode *defined_vars_head=NULL;

static bool is_var_defined(const char *name, int depth){
    for(DefinedVarNode *v=defined_vars_head;v!=NULL;v=v->next){
        if(strcmp(v->name,name)==0 && v->depth==depth) {
            return true;
        }
    }
    return false;
}

static void add_defined_var(const char *name, int depth){
    DefinedVarNode *v=(DefinedVarNode*)malloc(sizeof(DefinedVarNode));
    strncpy(v->name,name,255);
    v->name[255]='\0';
    v->depth=depth;
    v->next=defined_vars_head;
    defined_vars_head=v;
}

static void clear_defined_vars(void){
    while(defined_vars_head!=NULL){
        DefinedVarNode *next=defined_vars_head->next;
        free(defined_vars_head);
        defined_vars_head=next;
    }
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
                    printf("EXIT int@1"); // pozriet este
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
    printf("LABEL Ifj_write$\n");
    printf("CREATEFRAME\n");        
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");
    printf("WRITE LF@var\n");
    printf("PUSHS nil@nil\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read_str
    printf("LABEL Ifj_read_str$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result string\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //read_num
    printf("LABEL Ifj_read_num$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result float\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //floor
    printf("LABEL Ifj_floor$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@float\n");
    printf("POPS LF@float\n");
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@float\n");
    printf("JUMPIFNEQ floor_error$ LF@type string@float\n");
    printf("DEFVAR LF@result\n");
    printf("FLOAT2INT LF@result LF@float\n");
    printf("INT2FLOAT LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    printf("LABEL floor_error$\n");
    printf("EXIT int@25\n\n");
    //str       
    printf("LABEL Ifj_str$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("DEFVAR LF@result\n");
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@value\n");

    printf("JUMPIFEQ str_null$ LF@type string@nil\n");
    printf("JUMPIFEQ str_string$ LF@type string@string\n");
    printf("JUMPIFEQ str_float$ LF@type string@float\n");
    printf("JUMPIFEQ str_bool$ LF@type string@bool\n");
    printf("JUMPIFEQ str_int$ LF@type string@int\n");
    printf("EXIT int@25\n");

    printf("LABEL str_null$\n");
    printf("MOVE LF@result string@null\n");
    printf("JUMP str_done$\n");

    printf("LABEL str_bool$\n");
    printf("MOVE LF@result LF@value\n");
    printf("JUMP str_done$\n");

    printf("LABEL str_string$\n");
    printf("MOVE LF@result LF@value\n");
    printf("JUMP str_done$\n");

    printf("LABEL str_int$\n");
    printf("INT2STR LF@result LF@value\n");
    printf("JUMP str_done$\n");

    printf("LABEL str_float$\n");
    printf("DEFVAR LF@int_part\n");
    printf("FLOAT2INT LF@int_part LF@value\n");
    printf("INT2FLOAT LF@int_part LF@int_part\n");
    printf("JUMPIFEQ str_float_is_int$ LF@value LF@int_part\n");
    printf("FLOAT2STR LF@result LF@value\n");
    printf("JUMP str_done$\n");

    printf("LABEL str_float_is_int$\n");
    printf("FLOAT2INT LF@int_part LF@value\n");
    printf("INT2STR LF@result LF@int_part\n");

    printf("LABEL str_done$\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    //length
    printf("LABEL Ifj_length$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@string\n");
    printf("DEFVAR LF@type\n");
    printf("POPS LF@string\n");
    printf("TYPE LF@type LF@string\n");
    printf("JUMPIFNEQ length_error$ LF@type string@string\n");
    printf("DEFVAR LF@result\n");
    printf("STRLEN LF@result LF@string\n");
    printf("INT2FLOAT LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");   
    printf("LABEL length_error$\n");
    printf("EXIT int@25\n\n");
    //strcmp
    printf("LABEL Ifj_strcmp$\n");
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

    printf("DEFVAR LF@type1\n");
    printf("DEFVAR LF@type2\n");
    printf("TYPE LF@type1 LF@string\n");
    printf("TYPE LF@type2 LF@string2\n");
    printf("JUMPIFNEQ strcmp_error$ LF@type1 string@string\n");
    printf("JUMPIFNEQ strcmp_error$ LF@type2 string@string\n");
    
    printf("STRLEN LF@result1 LF@string\n");
    printf("STRLEN LF@result2 LF@string2\n");
    printf("DEFVAR LF@count\n");
    printf("DEFVAR LF@char1\n");
    printf("DEFVAR LF@char2\n");
    printf("MOVE LF@count int@0\n");
    printf("JUMPIFNEQ strcmp_CONDITION2$ LF@result2 LF@result1\n");
    printf("JUMPIFEQ  strcmp_ZERO$ LF@result1 int@0\n");
    printf("JUMPIFEQ  strcmp_ZERO$ LF@result2 int@0\n");

    printf("LABEL strcmp_LOOP$\n");
    printf("JUMPIFEQ strcmp_check_len$ LF@count LF@result1\n");  
    printf("JUMPIFEQ strcmp_check_len$ LF@count LF@result2\n"); 
    printf("GETCHAR LF@char1 LF@string LF@count\n");
    printf("GETCHAR LF@char2 LF@string2 LF@count\n");
    printf("JUMPIFNEQ strcmp_CONDITION$ LF@char1 LF@char2\n");
    printf("ADD LF@count LF@count int@1\n");
    printf("JUMP strcmp_LOOP$\n");

    printf("LABEL strcmp_check_len$\n");  
    printf("JUMPIFEQ strcmp_ZERO$ LF@result1 LF@result2\n");  
    printf("LT LF@cond LF@result1 LF@result2\n");             
    printf("JUMPIFEQ strcmp_MINUSONE$ LF@cond bool@true\n");
    printf("JUMP strcmp_ONE$\n");

    printf("LABEL strcmp_CONDITION$\n");
    printf("LT LF@cond LF@char1 LF@char2\n");
    printf("JUMPIFEQ strcmp_MINUSONE$ LF@cond bool@true\n");
    printf("JUMP strcmp_ONE$\n");

    printf("LABEL strcmp_CONDITION2$\n");
    printf("LT LF@cond LF@result1 LF@result2\n");
    printf("JUMPIFEQ strcmp_MINUSONE$ LF@cond bool@true\n");
    printf("JUMP strcmp_ONE$\n");

    printf("LABEL strcmp_MINUSONE$\n");
    printf("MOVE LF@result3 float@-0x1p+0\n");   
    printf("JUMP strcmp_DONE$\n");

    printf("LABEL strcmp_ONE$\n");
    printf("MOVE LF@result3 float@0x1p+0\n");   
    printf("JUMP strcmp_DONE$\n");

    printf("LABEL strcmp_ZERO$\n");
    printf("MOVE LF@result3 float@0x0p+0\n");

    printf("LABEL strcmp_DONE$\n");

    printf("PUSHS LF@result3\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    printf("LABEL strcmp_error$\n");
    printf("EXIT int@25\n\n");
    //substring     
    printf("LABEL Ifj_substring$\n");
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

    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@string\n");
    printf("JUMPIFNEQ substring_error$ LF@type string@string\n");
    printf("TYPE LF@type LF@i_f\n");
    printf("JUMPIFNEQ substring_error$ LF@type string@float\n");
    printf("TYPE LF@type LF@j_f\n");
    printf("JUMPIFNEQ substring_error$ LF@type string@float\n");

    printf("DEFVAR LF@is_int_i\n");
    printf("DEFVAR LF@is_int_j\n");
    printf("ISINT LF@is_int_i LF@i_f\n");
    printf("ISINT LF@is_int_j LF@j_f\n");
    printf("JUMPIFNEQ substring_error2$ LF@is_int_i bool@true\n");
    printf("JUMPIFNEQ substring_error2$ LF@is_int_j bool@true\n");

    printf("DEFVAR LF@i\n");
    printf("DEFVAR LF@j\n");
    printf("FLOAT2INT LF@i LF@i_f\n");
    printf("FLOAT2INT LF@j LF@j_f\n");

    printf("LT LF@cond LF@i int@0\n");
    printf("JUMPIFEQ substring_null$ LF@cond bool@true\n");

    printf("LT LF@cond LF@j int@0\n");
    printf("JUMPIFEQ substring_null$ LF@cond bool@true\n");

    printf("GT LF@cond LF@i LF@j\n");
    printf("JUMPIFEQ substring_null$ LF@cond bool@true\n");

    printf("DEFVAR LF@str_len\n");
    printf("STRLEN LF@str_len LF@string\n");
    printf("LT LF@cond LF@i LF@str_len\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ substring_null$ LF@cond bool@true\n");
    printf("GT LF@cond LF@j LF@str_len\n");
    printf("JUMPIFEQ substring_null$ LF@cond bool@true\n");

    printf("DEFVAR LF@count\n");
    printf("MOVE LF@count LF@i\n");
    printf("DEFVAR LF@char\n");

    printf("LABEL substring_loop$\n");
    printf("LT LF@cond LF@count LF@j\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ substring_done$ LF@cond bool@true\n");
    printf("GETCHAR LF@char LF@string LF@count\n");
    printf("CONCAT LF@result LF@result LF@char\n");
    printf("ADD LF@count LF@count int@1\n");
    printf("JUMP substring_loop$\n");

    printf("LABEL substring_null$\n");
    printf("MOVE LF@result nil@nil\n");

    printf("LABEL substring_done$\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    printf("LABEL substring_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL substring_error2$\n");
    printf("EXIT int@25\n\n");
    //ord           
    printf("LABEL Ifj_ord$\n");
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

    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@string\n");
    printf("JUMPIFNEQ ord_type_error$ LF@type string@string\n");
    printf("TYPE LF@type LF@i\n");
    printf("JUMPIFNEQ ord_type_error$ LF@type string@float\n");

    printf("DEFVAR LF@is_int\n");
    printf("ISINT LF@is_int LF@i\n");
    printf("JUMPIFNEQ ord_error2$ LF@is_int bool@true\n");

    printf("JUMPIFEQ ord_ERROR$ LF@str_len int@0\n");   
    printf("FLOAT2INT LF@result LF@i\n");          
    printf("LT LF@cond LF@result int@0\n");        
    printf("JUMPIFEQ ord_ERROR$ LF@cond bool@true\n");
    printf("LT LF@cond LF@result LF@str_len\n");
    printf("NOT LF@cond LF@cond\n");
    printf("JUMPIFEQ ord_ERROR$ LF@cond bool@true\n");

    printf("STRI2INT LF@result2 LF@string LF@result\n");
    printf("INT2FLOAT LF@result2 LF@result2\n"); 
    printf("JUMP ord_DONE$\n");

    printf("LABEL ord_ERROR$\n");
    printf("MOVE LF@result2 float@0x0p+0\n");

    printf("LABEL ord_DONE$\n");
    printf("PUSHS LF@result2\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    printf("LABEL ord_type_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL ord_error2$\n");
    printf("EXIT int@26\n\n");
    //chr
    printf("LABEL Ifj_chr$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@value\n");
    printf("JUMPIFNEQ chr_error$ LF@type string@float\n");

    printf("DEFVAR LF@is_int\n");
    printf("ISINT LF@is_int LF@value\n");
    printf("JUMPIFNEQ chr_error2$ LF@is_int bool@true\n");
    printf("DEFVAR LF@result\n");

    printf("FLOAT2INT LF@result LF@value\n");
    printf("INT2CHAR LF@result LF@result\n");
    printf("PUSHS LF@result\n");
    printf("POPFRAME\n");
    printf("RETURN\n\n");
    printf("LABEL chr_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL chr_error2$\n");
    printf("EXIT int@26\n\n");
}

void generate_code(Ast *root,Parser *parser){
    if(root==NULL){
        return;
    }
    printf(".IFJcode25\n");

    printf("DEFVAR GF@$tmp\n");
    printf("DEFVAR GF@$discard\n");
    htab_for_each(parser->globalVars,code_gen_globalvar);
    
    printf("JUMP $main\n\n");

    code_gen_wrenfunctions();


    for(AstList *func_list=root->ast.program.functions;func_list!=NULL;func_list=func_list->next){
        code_gen_function(func_list->node);
    }

    printf("\nLABEL $main\n");  
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("CALL main$0\n");  
    printf("POPFRAME\n");
    printf("CLEARS\n");
    printf("EXIT int@0\n");             
}

void define_all_local_vars(Ast *node) {
    if(node==NULL){
        return;
    }
    switch(node->type){
        case AST_BLOCK:
            for(AstList *stmt=node->ast.block.statements;stmt!=NULL;stmt=stmt->next){
                Ast *current=stmt->node;
                    define_all_local_vars(current);
            }
            break;
            
        case AST_ST_VAR: {
            const char *name=node->ast.st_var.name;
            int depth=node->ast.st_var.varDepth;
            
            if(!is_var_defined(name, depth)){
                printf("DEFVAR LF@%s%d\n",name,depth);
                printf("MOVE LF@%s%d nil@nil\n",name,depth);
                add_defined_var(name,depth);
            }
            break;
        }
        case AST_ST_IF:
            define_all_local_vars(node->ast.st_if.ifBlock);
            if (node->ast.st_if.elseBlock!=NULL){
                define_all_local_vars(node->ast.st_if.elseBlock);
            }
            break;
            
        case AST_ST_WHILE:
            define_all_local_vars(node->ast.st_while.body);
            break;
        
        case AST_ST_ASSIGN:{
            const char *name=node->ast.st_assign.name;
            int depth=node->ast.st_assign.varDepth;
            
            if(name[0]=='_' && name[1]=='_'){
                break;
            }
            
            if(!is_var_defined(name, depth)){
                printf("DEFVAR LF@%s%d\n",name,depth);
                printf("MOVE LF@%s%d nil@nil\n",name,depth);
                add_defined_var(name,depth);
            }
            break;
        }
            
        default:
            break;
    }
}

static bool block_ends_with_return(Ast *block) {
    if (block == NULL || block->type != AST_BLOCK) {
        return false;
    }
    
    // Nájdeme posledný statement v bloku
    AstList *last = block->ast.block.statements;
    if (last == NULL) {
        return false;
    }
    
    while (last->next != NULL) {
        last = last->next;
    }
    
    // Skontrolujeme či je to RETURN
    return (last->node != NULL && last->node->type == AST_ST_RETURN);
}

void code_gen_function(Ast *func){
    if(func==NULL){
        return;
    }
    if(func->type==AST_GETTER){
        printf("LABEL %s$getter\n",func->ast.getter.name);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        define_all_local_vars(func->ast.getter.body);
        code_gen_block(func->ast.getter.body);
        
        if (!block_ends_with_return(func->ast.getter.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPFRAME\n");
            printf("RETURN\n");
        }
    }
    else if(func->type==AST_SETTER){
        printf("LABEL %s$setter\n",func->ast.setter.name);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        printf("DEFVAR LF@%s%d\n",func->ast.setter.param,func->ast.setter.functionDepth);
        printf("POPS LF@%s%d\n",func->ast.setter.param,func->ast.setter.functionDepth);
        define_all_local_vars(func->ast.setter.body);
        code_gen_block(func->ast.setter.body);
        
        if (!block_ends_with_return(func->ast.setter.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPFRAME\n");
            printf("RETURN\n");
        }
    }
    else{  
        int param_count=0;
        for(AstList *p=func->ast.func.params;p!=NULL;p=p->next) {
            param_count++;
        }
        printf("LABEL %s$%d\n",func->ast.func.name,param_count);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        code_gen_params(func->ast.func.params);
        define_all_local_vars(func->ast.func.body);
        code_gen_block(func->ast.func.body);
        
        if (!block_ends_with_return(func->ast.func.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPFRAME\n");
            printf("RETURN\n");
        }
    }
}

void code_gen_params(AstList *params){
    if(params==NULL){
        return;
    }
    for(AstList *parameters=params;parameters!=NULL;parameters=parameters->next){
        if(parameters->node->type==AST_EX_ID){
            printf("DEFVAR LF@%s%d\n",parameters->node->ast.ex_id.name,parameters->node->ast.ex_id.varDepth);
            printf("POPS LF@%s%d\n",parameters->node->ast.ex_id.name,parameters->node->ast.ex_id.varDepth);
        }
    }
}

void code_gen_block(Ast *block){
    if(block==NULL){
        return;
    }

    for(AstList *statements_list=block->ast.block.statements;statements_list!=NULL;statements_list=statements_list->next){
        Ast *stmt=statements_list->node;
        code_gen_statements(stmt);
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
            printf("POPS LF@%s%d\n",statements->ast.st_assign.name,statements->ast.st_assign.varDepth);
        break;
    case AST_ST_IF:{
        unsigned long int count_if=new_label_id();
        printf("LABEL $if_start%lu\n",count_if);
        code_gen_expression(statements->ast.st_if.condition);
        printf("POPS GF@$tmp\n");
        printf("PUSHS GF@$tmp\n");
        printf("PUSHS nil@nil\n");              
        printf("JUMPIFEQS $if_else%lu\n",count_if);
        printf("PUSHS GF@$tmp\n");
        printf("PUSHS bool@false\n");              
        printf("JUMPIFEQS $if_else%lu\n",count_if);
        code_gen_block(statements->ast.st_if.ifBlock);
        printf("JUMP $if_end%lu\n",count_if);
        printf("LABEL $if_else%lu\n",count_if);
        if(statements->ast.st_if.elseBlock!=NULL)
        {
            code_gen_block(statements->ast.st_if.elseBlock);
        }
        printf("LABEL $if_end%lu\n",count_if);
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
        break;
    case AST_ST_WHILE:{
        unsigned long int count_while=new_label_id();
        printf("LABEL $while_start%lu\n",count_while);
        code_gen_expression(statements->ast.st_while.condition);
        printf("POPS GF@$tmp\n");
        printf("PUSHS GF@$tmp\n"); 
        printf("PUSHS nil@nil\n");   
        printf("JUMPIFEQS $while_end%lu\n",count_while);
        printf("PUSHS GF@$tmp\n");
        printf("PUSHS bool@false\n");              
        printf("JUMPIFEQS $while_end%lu\n",count_while);
        code_gen_block(statements->ast.st_while.body);
        printf("JUMP $while_start%lu\n",count_while);
        printf("LABEL $while_end%lu\n",count_while);
        break;
    }
    case AST_ST_EX:
        code_gen_expression(statements->ast.st_ex.ex);
        if (statements->ast.st_ex.ex->type == AST_EX_FUNC_CALL &&
        statements->ast.st_ex.ex->ast.ex_func_call.isSetter) {
        printf("POPS GF@$discard\n");  
    }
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
                printf("EXIT int@25\n");   
            }
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS string@%s\n",type);
            printf("EQS\n");
            break;
        }
        code_gen_expression(expression->ast.ex_binop.right);
        switch(expression->ast.ex_binop.op){
            case TOKEN_MUL: {
                unsigned long int counter = new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@res\n");
                printf("DEFVAR LF@tmp\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");
                printf("POPS LF@op1\n");

                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");

                printf("JUMPIFEQ str_int_mul_%ld$ LF@type1 string@string\n", counter);
                printf("JUMPIFEQ int_str_mul_%ld$ LF@type2 string@string\n", counter);

                printf("JUMPIFNEQ type_err_%ld$ LF@type1 string@float\n", counter);
                printf("JUMPIFNEQ type_err_%ld$ LF@type2 string@float\n", counter);

                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ type_err_%ld$ LF@is_int_1 LF@is_int_2\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("MULS\n");
                printf("JUMP mul_end_%ld$\n", counter);

                printf("LABEL str_int_mul_%ld$\n", counter);
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ type_err_%ld$ LF@is_int_2 bool@true\n", counter);
                printf("DEFVAR LF@int_op2\n");               
                printf("FLOAT2INT LF@int_op2 LF@op2\n");
                printf("MOVE LF@res string@\n");
                printf("DEFVAR LF@i\n");
                printf("MOVE LF@i int@0\n");
                printf("LABEL str_int_loop_%ld$\n", counter);
                printf("JUMPIFEQ str_int_done_%ld$ LF@i LF@int_op2\n", counter);
                printf("CONCAT LF@res LF@res LF@op1\n");
                printf("ADD LF@i LF@i int@1\n");
                printf("JUMP str_int_loop_%ld$\n", counter);
                printf("LABEL str_int_done_%ld$\n", counter);
                printf("PUSHS LF@res\n");
                printf("JUMP mul_end_%ld$\n", counter);

                printf("LABEL int_str_mul_%ld$\n", counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("JUMPIFNEQ type_err_%ld$ LF@is_int_1 bool@true\n", counter);
                printf("DEFVAR LF@int_op1\n");               
                printf("FLOAT2INT LF@int_op1 LF@op1\n"); 
                printf("MOVE LF@res string@\n");
                printf("DEFVAR LF@i\n");
                printf("MOVE LF@i int@0\n");
                printf("LABEL int_str_loop_%ld$\n", counter);
                printf("JUMPIFEQ int_str_done_%ld$ LF@i LF@int_op1\n", counter);
                printf("CONCAT LF@res LF@res LF@op2\n");
                printf("ADD LF@i LF@i int@1\n");
                printf("JUMP int_str_loop_%ld$\n", counter);
                printf("LABEL int_str_done_%ld$\n", counter);
                printf("PUSHS LF@res\n");
                printf("JUMP mul_end_%ld$\n", counter);

                printf("LABEL type_err_%ld$\n", counter);
                printf("EXIT int@25\n");

                printf("LABEL mul_end_%ld$\n", counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_PLUS:
            {
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@res\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");  

                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");

                printf("JUMPIFNEQ str_add_error%ld$ LF@type1 LF@type2\n",counter);

                printf("JUMPIFEQ str_add%ld$ LF@type1 string@string\n",counter);

                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ str_add_error%ld$ LF@is_int_1 LF@is_int_2\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("ADDS\n");
                printf("JUMP plus_end%ld$\n",counter);

                printf("LABEL str_add%ld$\n",counter);
                printf("CONCAT LF@res LF@op1 LF@op2\n");
                printf("PUSHS LF@res\n");
                printf("JUMP plus_end%ld$\n",counter);

                printf("LABEL str_add_error%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("LABEL plus_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_MINUS:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFEQ minus%ld$ LF@type1 string@string\n",counter);
                printf("JUMPIFEQ minus%ld$ LF@type1 string@bool\n",counter);
                printf("JUMPIFEQ minus%ld$ LF@type1 string@nil\n",counter);

                printf("JUMPIFEQ minus%ld$ LF@type2 string@string\n",counter);
                printf("JUMPIFEQ minus%ld$ LF@type2 string@bool\n",counter);
                printf("JUMPIFEQ minus%ld$ LF@type2 string@nil\n",counter);

                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ minus%ld$ LF@is_int_1 LF@is_int_2\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("SUBS\n");
                printf("JUMP minus_end%ld$\n",counter);  
                
                printf("LABEL minus%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("LABEL minus_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_DIV:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFNEQ div%ld$ LF@type1 string@float\n",counter);
                printf("JUMPIFNEQ div%ld$ LF@type2 string@float\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("DIVS\n");
                printf("JUMP div_end%ld$\n",counter);  
                
                printf("LABEL div%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("LABEL div_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_LT:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFEQ lt%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ lt%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ lt%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ lt_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL lt_continue%ld$\n",counter);
                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("LTS\n");
                printf("JUMP lt_end%ld$\n",counter);  
                
                printf("LABEL lt%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP lt_end%ld$\n",counter);

                printf("LABEL lt_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ lt%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP lt_continue%ld$\n",counter);

                printf("LABEL lt_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_GT:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFEQ gt%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ gt%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ gt%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ gt_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL gt_continue%ld$\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("GTS\n");
                printf("JUMP gt_end%ld$\n",counter);  
                
                printf("LABEL gt%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP gt_end%ld$\n",counter);

                printf("LABEL gt_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ gt%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP gt_continue%ld$\n",counter);
                printf("LABEL gt_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_EQ:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");

                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");

                printf("JUMPIFEQ eq_continue%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ eq_continue%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ eq%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ eq_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL eq_continue%ld$\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("EQS\n");
                printf("JUMP eq_end%ld$\n",counter);  
                
                printf("LABEL eq%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP eq_end%ld$\n",counter);

                printf("LABEL eq_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ eq%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP eq_continue%ld$\n",counter);
                printf("LABEL eq_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_NEQ:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");

                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");

                printf("JUMPIFEQ neq_continue%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ neq_continue%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ neq%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ neq_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL neq_continue%ld$\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("EQS\n");
                printf("NOTS\n");
                printf("JUMP neq_end%ld$\n",counter);  
                
                printf("LABEL neq%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP neq_end%ld$\n",counter);

                printf("LABEL neq_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ neq%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP neq_continue%ld$\n",counter);
                printf("LABEL neq_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_GE:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFEQ ge%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ ge%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ ge%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ ge_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL ge_continue%ld$\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("LTS\n");
                printf("NOTS\n");
                printf("JUMP ge_end%ld$\n",counter);  
                
                printf("LABEL ge%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP ge_end%ld$\n",counter);

                printf("LABEL ge_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ ge%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP ge_continue%ld$\n",counter);
                printf("LABEL ge_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
            case TOKEN_LE:{
                unsigned long int counter=new_label_id();
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("DEFVAR LF@op1\n");
                printf("DEFVAR LF@op2\n");
                printf("DEFVAR LF@type1\n");
                printf("DEFVAR LF@type2\n");
                printf("DEFVAR LF@is_int_1\n");
                printf("DEFVAR LF@is_int_2\n");

                printf("POPS LF@op2\n");  
                printf("POPS LF@op1\n");
                printf("TYPE LF@type1 LF@op1\n");
                printf("TYPE LF@type2 LF@op2\n");
                printf("JUMPIFEQ le%ld$ LF@type1 string@nil\n",counter);
                printf("JUMPIFEQ le%ld$  LF@type2 string@nil\n",counter);
                printf("JUMPIFNEQ le%ld$ LF@type1 LF@type2\n",counter);
                printf("JUMPIFEQ le_int%ld$ LF@type1 string@float\n",counter);
                printf("LABEL le_continue%ld$\n",counter);

                printf("PUSHS LF@op1\n");
                printf("PUSHS LF@op2\n");
                printf("GTS\n");
                printf("NOTS\n");
                printf("JUMP le_end%ld$\n",counter);  
                
                printf("LABEL le%ld$\n",counter);
                printf("EXIT int@25\n");
                printf("JUMP le_end%ld$\n",counter);

                printf("LABEL le_int%ld$\n",counter);
                printf("ISINT LF@is_int_1 LF@op1\n");
                printf("ISINT LF@is_int_2 LF@op2\n");
                printf("JUMPIFNEQ le%ld$ LF@is_int_1 LF@is_int_2\n",counter);
                printf("JUMP le_continue%ld$\n",counter);
                printf("LABEL le_end%ld$\n",counter);
                printf("POPFRAME\n");
                break;
            }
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
    case AST_GETTER:{
        printf("CALL %s$getter\n",expression->ast.getter.name);
        break;
    }
    case AST_SETTER:{
        for(AstList *arguments=expression->ast.ex_func_call.args;
            arguments!=NULL; arguments=arguments->next){
            code_gen_expression(arguments->node);
        }
        printf("CALL %s$setter\n",expression->ast.setter.name);
        break;
    }
    case AST_EX_FUNC_CALL:{
        int param_count=0;
        for(AstList *p=expression->ast.ex_func_call.args;p!=NULL;p=p->next) {
            param_count++;
        }
        AstList *arguments=expression->ast.ex_func_call.args;
        for(;arguments!=NULL;arguments=arguments->next){
            code_gen_expression(arguments->node);
        }
        if(strncmp(expression->ast.ex_func_call.name,"Ifj.",4)==0){
            printf("CALL Ifj_%s$\n",expression->ast.ex_func_call.name+4);
        }
        else if(expression->ast.ex_func_call.isGetter){
            printf("CALL %s$getter\n",expression->ast.ex_func_call.name);
        }
        else if(expression->ast.ex_func_call.isSetter){
            printf("CALL %s$setter\n",expression->ast.ex_func_call.name);
        }
        else{
        printf("CALL %s$%d\n",expression->ast.ex_func_call.name,param_count);
        }
        break;
    }
    case AST_EX_GID:
        printf("PUSHS GF@%s\n",expression->ast.ex_gid.name);
        break;
    case AST_EX_ID:
        printf("PUSHS LF@%s%d\n",expression->ast.ex_id.name,expression->ast.ex_id.varDepth);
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