// - - - ------------------- codegen.c -------------------- - - -
// Projekt: Implementácia generátoru kódu
// Autor: Andrej Vadovsky (xvadova00)
//

#include "code_gen.h"

/// @brief Globalne pocitadlo pre generovanie unikatnych labelov
unsigned long int __counter = 0;

/// @brief Zvysuje pocitadlo pre generovanie unikatnych labelov
/// @return Inkrementovane pocitadlo
unsigned long new_label_id(void) {
    return __counter++;
}

/// @brief Linked list pouzity na to, aby sme predisli duplikacnemu DEFVAR
typedef struct DefinedVar {
    char *name;               ///< Nazov premennej
    int depth;                ///< Hlbka scope premennej
    struct DefinedVar *next;  ///< Pointer na dalsi prvok v liste
} DefinedVar;

/// @brief Hlavicka linked listu definovanych premennych
static DefinedVar *defined_vars = NULL;

/// @brief Pozera ci je premenna definovana na danej hlbke
/// @param name Nazov premennej
/// @param depth Hlbka premennej
/// @return true ak je definovana, inak false
static bool is_var_defined(const char *name, int depth) {
    for (DefinedVar *v = defined_vars; v != NULL; v = v->next) {
        if (strcmp(v->name, name) == 0 && v->depth == depth) {
            return true;
        }
    }
    return false;
}

/// @brief Prida premennu do linked listu definovanych premennych
/// @param name Nazov premennej
/// @param depth Hlbka premennej
/// @note Pri chybe alokacie pamati ukonci program s kodom INTERNAL_ERROR
static void add_defined_var(const char *name, int depth) {
    DefinedVar *v = malloc(sizeof(DefinedVar));
    if (v == NULL) {
        exit(INTERNAL_ERROR);
    }
    v->name = func_strdup(name);
    if (v->name == NULL) {
        free(v);
        exit(INTERNAL_ERROR);
    }
    v->depth = depth;
    v->next = defined_vars;
    defined_vars = v;
}

/// @brief Odstrani vsetky premenne z linked listu a uvolni pamat
/// @note Vola sa na zaciatku generovania kazdej funkcie
static void clear_defined_vars(void) {
    while (defined_vars != NULL) {
        DefinedVar *next = defined_vars->next;
        free(defined_vars->name);
        free(defined_vars);
        defined_vars = next;
    }
}

/// @brief Konvertuje hexadecimalny znak na integer hodnotu
/// @param s Hexadecimalny znak ('0'-'9', 'a'-'f', 'A'-'F')
/// @return Integer hodnota (0-15) alebo -1 ak je znak neplatny
int hex(char s) {
    if (s >= '0' && s <= '9') {
        s = s - '0';
        return s;
    }
    if (s >= 'a' && s <= 'f') {
        s = s - 'a' + 10;
        return s;
    }
    if (s >= 'A' && s <= 'F') {
        s = s - 'A' + 10;
        return s;
    }
    return -1;
}

/// @brief Premeni escape sekvencie v stringu na IFJcode25 format
/// @param expression AST uzol obsahujuci string hodnotu
/// @details Spracovava nasledujuce escape sekvencie:
/// - \\n -> \\010 (novy riadok)
/// - \\" -> \\034 (uvodzovka)
/// - \\t -> \\009 (tabulator)
/// - \\\\ -> \\092 (lomitko)
/// - \\r -> \\013 (carriage return)
/// - \\xHH -> \\DDD (hexadecimalna hodnota na desiatkovu)
/// @note Znaky <=32, #, a \\ su escapovane do formatu \\DDD
void escape_sequence(Ast *expression) {
    const char *name = expression->ast.ex_string.value;
    for (int i = 0; name[i] != '\0'; i++) {
        if (name[i] == '\\') {
            i++;
            switch (name[i]) {
                case ('n'):
                    printf("\\010");
                    break;
                case ('"'):
                    printf("\\034");
                    break;
                case ('t'):
                    printf("\\009");
                    break;
                case ('\\'):
                    printf("\\092");
                    break;
                case ('r'):
                    printf("\\013");
                    break;
                case ('x'):
                    if (name[i + 1] && name[i + 2]) {
                        int h1 = hex(name[i + 1]);
                        int h2 = hex(name[i + 2]);
                        if (h1 >= 0 && h2 >= 0) {
                            int val = h1 * 16 + h2;
                            printf("\\%03d", val);
                        }
                        i = i + 2;
                        break;
                    }
                    printf("\\092");
                    break;
                default:
                    exit(LEXICAL_ERROR);
                    break;
            }
        } else {
            if (name[i] <= 32 || name[i] == 35 || name[i] == 92)
                printf("\\%03d", name[i]);
            else
                putchar(name[i]);
        }
    }
}

/// @brief Deklaruje globalnu premennu v IFJcode25
/// @param pair Par z hashovacej tabulky obsahujuci info o premennej
/// @details Generuje:
/// - DEFVAR GF@nazov_premennej
/// - MOVE GF@nazov_premennej nil@nil (inicializacia na nil)
void code_gen_globalvar(htab_pair_t *pair) {
    printf("DEFVAR GF@%s\n", pair->key);
    printf("MOVE GF@%s nil@nil\n", pair->key);
}

/// @brief Generuje implementacie vstavanych Wren/IFJ funkcii
/// @details Generuje nasledujuce funkcie:
/// - Ifj_write$ - vypise hodnotu na stdout
/// - Ifj_read_str$ - nacita string zo stdin
/// - Ifj_read_num$ - nacita cislo zo stdin
/// - Ifj_floor$ - zaokruhli float nadol na celociselnu hodnotu
/// - Ifj_str$ - konvertuje hodnotu na string reprezentaciu
/// - Ifj_length$ - vrati dlzku stringu ako float
/// - Ifj_strcmp$ - porovnava dva stringy lexikograficky (vracia -1, 0, 1)
/// - Ifj_substring$ - extrahuje podretazec zo stringu
/// - Ifj_ord$ - vrati ASCII hodnotu znaku na danom indexe
/// - Ifj_chr$ - konvertuje ASCII hodnotu na znak
void code_gen_wrenfunctions(void) {
    // write
    printf("LABEL Ifj_write$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@var\n");

    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@var\n");

    printf("JUMPIFNEQ write$ LF@type string@float\n");

    printf("DEFVAR LF@is_int\n");
    printf("ISINT LF@is_int LF@var\n");
    printf("JUMPIFEQ write_as_int$ LF@is_int bool@true\n");

    printf("WRITE LF@var\n");
    printf("JUMP write_done$\n");

    printf("LABEL write_as_int$\n");
    printf("DEFVAR LF@int_val\n");
    printf("FLOAT2INT LF@int_val LF@var\n");
    printf("WRITE LF@int_val\n");
    printf("JUMP write_done$\n");

    printf("LABEL write$\n");
    printf("WRITE LF@var\n");

    printf("LABEL write_done$\n");
    printf("PUSHS nil@nil\n");
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    // read_str
    printf("LABEL Ifj_read_str$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result string\n");
    printf("PUSHS LF@result\n");
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    // read_num
    printf("LABEL Ifj_read_num$\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@result\n");
    printf("READ LF@result float\n");
    printf("PUSHS LF@result\n");
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    // floor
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL floor_error$\n");
    printf("EXIT int@25\n\n");
    // str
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    // length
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL length_error$\n");
    printf("EXIT int@25\n\n");
    // strcmp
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL strcmp_error$\n");
    printf("EXIT int@25\n\n");
    // substring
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL substring_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL substring_error2$\n");
    printf("EXIT int@25\n\n");
    // ord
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL ord_type_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL ord_error2$\n");
    printf("EXIT int@26\n\n");
    // chr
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
    printf("POPS GF@$tmp\n");
    printf("POPFRAME\n");
    printf("PUSHS GF@$tmp\n");
    printf("RETURN\n\n");
    printf("LABEL chr_error$\n");
    printf("EXIT int@25\n\n");
    printf("LABEL chr_error2$\n");
    printf("EXIT int@26\n\n");
}

/// @brief Hlavny vstupny bod pre generovanie IFJcode25 kodu
/// @param root Koren AST stromu (AST_PROGRAM)
/// @param parser Parser obsahujuci informacie o globalnych premennych
/// @details Generuje v tomto poradi:
/// 1. .IFJcode25 hlavicku
/// 2. Globalne pomocne premenne ($tmp, $discard, $tmp_type)
/// 3. Pomocne premenne pre binarne operacie (binop_*)
/// 4. Deklaracie globalnych premennych
/// 5. Skok na $main
/// 6. Implementacie vstavanych funkcii
/// 7. Uzivatelom definovane funkcie
/// 8. $main label a volanie main$0
void generate_code(Ast *root, Parser *parser) {
    if (root == NULL) {
        return;
    }
    printf(".IFJcode25\n");

    // Globalne pomocne premenne
    printf("DEFVAR GF@$tmp\n");
    printf("DEFVAR GF@$discard\n");
    printf("DEFVAR GF@$tmp_type\n");

    // Premenne pre binarne operacie
    printf("DEFVAR GF@binop_op1\n");
    printf("DEFVAR GF@binop_op2\n");
    printf("DEFVAR GF@binop_type1\n");
    printf("DEFVAR GF@binop_type2\n");
    printf("DEFVAR GF@binop_res\n");
    printf("DEFVAR GF@binop_tmp\n");
    printf("DEFVAR GF@binop_is_int_1\n");
    printf("DEFVAR GF@binop_is_int_2\n");
    printf("DEFVAR GF@binop_int_op1\n");
    printf("DEFVAR GF@binop_int_op2\n");
    printf("DEFVAR GF@binop_i\n");

    htab_for_each(parser->globalVars, code_gen_globalvar);

    printf("JUMP $main\n\n");

    code_gen_wrenfunctions();

    for (AstList *func_list = root->ast.program.functions; func_list != NULL; func_list = func_list->next) {
        code_gen_function(func_list->node);
    }

    printf("\nLABEL $main\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("CALL main$0\n");
    printf("POPFRAME\n");
    printf("CLEARS\n");
    printf("EXIT int@0\n");
    clear_defined_vars();
}

/// @brief Predeklaruje vsetky lokalne premenne v danom bloku rekurzivne
/// @param node AST uzol (moze byt blok, if, while, var, assign)
/// @details Prechadza cely AST a pre kazdu premennu vygeneruje DEFVAR a MOVE nil@nil.
void define_all_local_vars(Ast *node) {
    if (node == NULL) {
        return;
    }
    switch (node->type) {
        case AST_BLOCK:
            for (AstList *stmt = node->ast.block.statements; stmt != NULL; stmt = stmt->next) {
                Ast *current = stmt->node;
                define_all_local_vars(current);
            }
            break;

        case AST_ST_VAR: {
            const char *name = node->ast.st_var.name;
            int depth = node->ast.st_var.varDepth;

            if (!is_var_defined(name, depth)) {
                printf("DEFVAR LF@%s%d\n", name, depth);
                printf("MOVE LF@%s%d nil@nil\n", name, depth);
                add_defined_var(name, depth);
            }
            break;
        }
        case AST_ST_IF:
            define_all_local_vars(node->ast.st_if.ifBlock);
            if (node->ast.st_if.elseBlock != NULL) {
                define_all_local_vars(node->ast.st_if.elseBlock);
            }
            break;

        case AST_ST_WHILE:
            define_all_local_vars(node->ast.st_while.body);
            break;

        case AST_ST_ASSIGN: {
            const char *name = node->ast.st_assign.name;
            int depth = node->ast.st_assign.varDepth;

            if (name[0] == '_' && name[1] == '_') {
                break;
            }

            if (!is_var_defined(name, depth)) {
                printf("DEFVAR LF@%s%d\n", name, depth);
                printf("MOVE LF@%s%d nil@nil\n", name, depth);
                add_defined_var(name, depth);
            }
            break;
        }

        default:
            break;
    }
}

/// @brief Zistuje ci sa blok konci returnom
/// @param block AST uzol reprezentujuci blok kodu
/// @return true ak sa posledny statement v bloku je return, inak false
/// @details Prechadza linked listom statements az na koniec a kontroluje typ posledneho uzla
static bool block_ends_with_return(Ast *block) {
    if (block == NULL || block->type != AST_BLOCK) {
        return false;
    }
    AstList *last = block->ast.block.statements;
    if (last == NULL) {
        return false;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    return (last->node != NULL && last->node->type == AST_ST_RETURN);
}

/// @brief Generuje IFJcode25 pre funkciu (standardnu, getter alebo setter)
/// @param func AST uzol reprezentujuci funkciu (AST_FUNC, AST_GETTER alebo AST_SETTER)
/// @details Vykonava nasledujuce kroky:
/// 1. Vycisti linked list definovanych premennych
/// 2. Vygeneruje label funkcie (nazov$pocet_parametrov alebo nazov$getter/setter)
/// 3. Vytvori novy frame a pushne ho
/// 4. Pre setter definuje parameter a popne ho zo stacku
/// 5. Predeklaruje vsetky lokalne premenne v tele funkcie
/// 6. Vygeneruje kod pre telo funkcie
/// 7. Ak funkcia nekonci returnom, prida implicitny return nil
void code_gen_function(Ast *func) {
    if (func == NULL) {
        return;
    }
    clear_defined_vars();
    if (func->type == AST_GETTER) {
        printf("LABEL %s$getter\n", func->ast.getter.name);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        define_all_local_vars(func->ast.getter.body);
        code_gen_block(func->ast.getter.body);

        if (!block_ends_with_return(func->ast.getter.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPS GF@$tmp\n");
            printf("POPFRAME\n");
            printf("PUSHS GF@$tmp\n");
            printf("RETURN\n");
        }
    } else if (func->type == AST_SETTER) {
        printf("LABEL %s$setter\n", func->ast.setter.name);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        printf("DEFVAR LF@%s%d\n", func->ast.setter.param, func->ast.setter.functionDepth);
        printf("POPS LF@%s%d\n", func->ast.setter.param, func->ast.setter.functionDepth);
        add_defined_var(func->ast.setter.param, func->ast.setter.functionDepth);
        define_all_local_vars(func->ast.setter.body);
        code_gen_block(func->ast.setter.body);

        if (!block_ends_with_return(func->ast.setter.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPS GF@$tmp\n");
            printf("POPFRAME\n");
            printf("PUSHS GF@$tmp\n");
            printf("RETURN\n");
        }
    } else {
        int param_count = 0;
        for (AstList *p = func->ast.func.params; p != NULL; p = p->next) {
            param_count++;
        }
        printf("LABEL %s$%d\n", func->ast.func.name, param_count);
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        code_gen_params(func->ast.func.params);
        define_all_local_vars(func->ast.func.body);
        code_gen_block(func->ast.func.body);

        if (!block_ends_with_return(func->ast.func.body)) {
            printf("PUSHS nil@nil\n");
            printf("POPS GF@$tmp\n");
            printf("POPFRAME\n");
            printf("PUSHS GF@$tmp\n");
            printf("RETURN\n");
        }
    }
}

/// @brief Generuje kod pre parametre funkcie
/// @param params Linked list parametrov funkcie (AST_EX_ID uzly)
/// @details Pre kazdy parameter:
/// - Vygeneruje DEFVAR pre lokalnu premennu s menom a hlbkou
/// - Popne hodnotu zo stacku do tejto premennej
/// - Prida premennu do linked listu definovanych premennych
/// @note Parametre su na stacku v obratenom poradi ako boli pushnute,
/// preto ich popujeme rekurzivne od konca
void code_gen_params(AstList *params) {
    if (params == NULL) {
        return;
    }
    code_gen_params(params->next);
    if (params->node->type == AST_EX_ID) {
        printf("DEFVAR LF@%s%d\n", params->node->ast.ex_id.name, params->node->ast.ex_id.varDepth);
        printf("POPS LF@%s%d\n", params->node->ast.ex_id.name, params->node->ast.ex_id.varDepth);
        add_defined_var(params->node->ast.ex_id.name, params->node->ast.ex_id.varDepth);
    }
}

/// @brief Generuje kod pre blok prikazov
/// @param block AST uzol typu AST_BLOCK
/// @details Postupne prechadza linked listom statements a pre kazdy vola code_gen_statements
void code_gen_block(Ast *block) {
    if (block == NULL) {
        return;
    }

    for (AstList *statements_list = block->ast.block.statements; statements_list != NULL; statements_list = statements_list->next) {
        Ast *stmt = statements_list->node;
        code_gen_statements(stmt);
    }
}

/// @brief Generuje IFJcode25 pre jednotlive prikazy
/// @param statements AST uzol reprezentujuci prikaz
/// @details Spracovava nasledujuce typy prikazov:
/// - AST_ST_ASSIGN: priradenie hodnoty do premennej (globalnej alebo lokalnej)
/// - AST_ST_IF: podmieneny prikaz s kontrolou nil a false hodnot
/// - AST_ST_RETURN: navrat z funkcie (s hodnotou alebo nil)
/// - AST_ST_VAR: deklaracia premennej (uz je definovana v define_all_local_vars)
/// - AST_ST_WHILE: cyklus s kontrolou podmienky na nil a false
/// - AST_ST_EX: vyhodnotenie vyrazu (s vyhodenim navratovej hodnoty pre func call)
/// - AST_BLOCK: vnoreny blok prikazov
/// @note Pri IF a WHILE sa kontroluje nie len false, ale aj nil ako false hodnota
void code_gen_statements(Ast *statements) {
    if (statements == NULL) {
        return;
    }
    switch (statements->type) {
        case AST_ST_ASSIGN:
            code_gen_expression(statements->ast.st_assign.ex);
            if (statements->ast.st_assign.name[0] == '_' && statements->ast.st_assign.name[1] == '_')
                printf("POPS GF@%s\n", statements->ast.st_assign.name);
            else
                printf("POPS LF@%s%d\n", statements->ast.st_assign.name, statements->ast.st_assign.varDepth);
            break;
        case AST_ST_IF: {
            unsigned long int count_if = new_label_id();
            printf("LABEL $if_start%lu\n", count_if);
            code_gen_expression(statements->ast.st_if.condition);
            printf("POPS GF@$tmp\n");

            // Kontrola na nil
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS nil@nil\n");
            printf("JUMPIFEQS $if_else%lu\n", count_if);

            // Kontrola na false (ak je typ bool)
            printf("TYPE GF@$tmp_type GF@$tmp\n");
            printf("JUMPIFEQ $check_false_%lu GF@$tmp_type string@bool\n", count_if);
            printf("JUMP $if_body_%lu\n", count_if);

            printf("LABEL $check_false_%lu\n", count_if);
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS $if_else%lu\n", count_if);

            printf("LABEL $if_body_%lu\n", count_if);
            code_gen_block(statements->ast.st_if.ifBlock);
            printf("JUMP $if_end%lu\n", count_if);
            printf("LABEL $if_else%lu\n", count_if);
            if (statements->ast.st_if.elseBlock != NULL) {
                code_gen_block(statements->ast.st_if.elseBlock);
            }
            printf("LABEL $if_end%lu\n", count_if);
            break;
        }
        case AST_ST_RETURN:
            if (statements->ast.st_return.ex != NULL) {
                code_gen_expression(statements->ast.st_return.ex);
            } else {
                printf("PUSHS nil@nil\n");
            }
            printf("POPS GF@$tmp\n");
            printf("POPFRAME\n");
            printf("PUSHS GF@$tmp\n");
            printf("RETURN\n");
            break;
        case AST_ST_VAR:
            break;
        case AST_ST_WHILE: {
            unsigned long int count_while = new_label_id();
            printf("LABEL $while_start%lu\n", count_while);
            code_gen_expression(statements->ast.st_while.condition);
            printf("POPS GF@$tmp\n");

            // Kontrola na nil
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS nil@nil\n");
            printf("JUMPIFEQS $while_end%lu\n", count_while);

            // Kontrola na false (ak je typ bool)
            printf("TYPE GF@$tmp_type GF@$tmp\n");
            printf("JUMPIFEQ $check_false_while_%lu GF@$tmp_type string@bool\n", count_while);
            printf("JUMP $while_body_%lu\n", count_while);

            printf("LABEL $check_false_while_%lu\n", count_while);
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS $while_end%lu\n", count_while);

            printf("LABEL $while_body_%lu\n", count_while);
            code_gen_block(statements->ast.st_while.body);
            printf("JUMP $while_start%lu\n", count_while);
            printf("LABEL $while_end%lu\n", count_while);
            break;
        }
        case AST_ST_EX:
            code_gen_expression(statements->ast.st_ex.ex);
            // Vyhodime navratovu hodnotu pre volania funkcii
            if (statements->ast.st_ex.ex->type == AST_EX_FUNC_CALL || statements->ast.st_ex.ex->type == AST_GETTER ||
                statements->ast.st_ex.ex->type == AST_SETTER) {
                printf("POPS GF@$discard\n");
            }
            break;
        case AST_BLOCK:
            code_gen_block(statements);
            break;

        default:
            break;
    }
}

/// @brief Generuje IFJcode25 pre vyrazy
/// @param expression AST uzol reprezentujuci vyraz
/// @details Spracovava nasledujuce typy vyrazov:
/// - AST_EX_BINOP: binarne operacie (+, -, *, /, <, >, <=, >=, ==, !=, is)
///   * TOKEN_MUL: nasobenie cisel alebo opakovanie stringov
///   * TOKEN_PLUS: scitanie cisel alebo zretazenie stringov
///   * TOKEN_MINUS, TOKEN_DIV: aritmeticke operacie len pre cisla
///   * TOKEN_LT, TOKEN_GT, TOKEN_LE, TOKEN_GE: porovnania (nie pre nil)
///   * TOKEN_EQ, TOKEN_NEQ: porovnania (vratane nil)
///   * TOKEN_KW_IS: typova kontrola pomocou TYPE instrukcie
/// - AST_EX_BOOL: boolean konstanty (true/false)
/// - AST_GETTER/AST_SETTER: volanie getter/setter funkcii
/// - AST_EX_FUNC_CALL: volanie funkcii (standardnych, Ifj.*, getter, setter)
/// - AST_EX_GID: globalna premenna
/// - AST_EX_ID: lokalna premenna
/// - AST_EX_NULL: nil hodnota
/// - AST_EX_NUM: numericka konstanta (float v hexadecimalnom formate)
/// - AST_EX_STRING: stringova konstanta (s escape sekvenciami)
/// @note Vsetky binarne operacie vykonavaju typovu kontrolu a pri nespravnych typoch
/// konci s EXIT int@26 (chyba typovej kompatibility)
void code_gen_expression(Ast *expression) {
    if (expression == NULL) {
        return;
    }
    switch (expression->type) {
        case AST_EX_NEG: {
            unsigned long int counter = new_label_id();  
            code_gen_expression(expression->ast.ex_neg.ex);

            printf("POPS GF@$tmp\n");

            printf("TYPE GF@$tmp_type GF@$tmp\n");
            printf("JUMPIFNEQ neg_error_%lu$ GF@$tmp_type string@float\n", counter);  

            printf("PUSHS float@0x0p+0\n");
            printf("PUSHS GF@$tmp\n");
            printf("SUBS\n");
            printf("JUMP neg_end_%lu$\n", counter);

            printf("LABEL neg_error_%lu$\n", counter);
            printf("EXIT int@26\n");

            printf("LABEL neg_end_%lu$\n", counter);
            break;
        }
        case AST_EX_TERNARY: {
            unsigned long int counter = new_label_id();

            code_gen_expression(expression->ast.ex_ternary.condition);
            printf("POPS GF@$tmp\n");

            printf("PUSHS GF@$tmp\n");
            printf("PUSHS nil@nil\n");
            printf("JUMPIFEQS ternary_false_%lu$\n", counter);

            printf("TYPE GF@$tmp_type GF@$tmp\n");
            printf("JUMPIFEQ ternary_check_false_%lu$ GF@$tmp_type string@bool\n", counter);
            printf("JUMP ternary_true_%lu$\n", counter);

            printf("LABEL ternary_check_false_%lu$\n", counter);
            printf("PUSHS GF@$tmp\n");
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS ternary_false_%lu$\n", counter);

            printf("LABEL ternary_true_%lu$\n", counter);
            code_gen_expression(expression->ast.ex_ternary.trueExpr);
            printf("JUMP ternary_end_%lu$\n", counter);

            printf("LABEL ternary_false_%lu$\n", counter);
            code_gen_expression(expression->ast.ex_ternary.falseExpr);

            printf("LABEL ternary_end_%lu$\n", counter);
            break;
        }
        case AST_EX_BINOP:
            code_gen_expression(expression->ast.ex_binop.left);
            if (expression->ast.ex_binop.op == TOKEN_KW_IS) {
                printf("POPS GF@$tmp\n");
                printf("TYPE GF@$tmp GF@$tmp\n");
                const char *type = NULL;
                if (expression->ast.ex_binop.right->type == AST_EX_TYPE) {
                    switch (expression->ast.ex_binop.right->ast.ex_type.type) {
                        case (TYPE_NULL):
                            type = "nil";
                            break;
                        case (TYPE_NUM):
                            type = "float";
                            break;
                        case (TYPE_STRING):
                            type = "string";
                            break;
                        default:
                            type = "bool";
                            break;
                    }

                } else {
                    printf("EXIT int@26\n");
                }
                printf("PUSHS GF@$tmp\n");
                printf("PUSHS string@%s\n", type);
                printf("EQS\n");
                break;
            }
            code_gen_expression(expression->ast.ex_binop.right);
            switch (expression->ast.ex_binop.op) {
                case TOKEN_MUL: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");

                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Kontrola na nil
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_type2 string@nil\n", counter);
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_type1 string@bool\n", counter);
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_type2 string@bool\n", counter);

                    // Kontrola pre string * int alebo int * string
                    printf("JUMPIFEQ str_int_mul_%ld$ GF@binop_type1 string@string\n", counter);
                    printf("JUMPIFEQ int_str_mul_%ld$ GF@binop_type2 string@string\n", counter);

                    // Standardne nasobenie cisel
                    printf("JUMPIFNEQ type_err_%ld$ GF@binop_type1 string@float\n", counter);
                    printf("JUMPIFNEQ type_err_%ld$ GF@binop_type2 string@float\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("MULS\n");
                    printf("JUMP mul_end_%ld$\n", counter);

                    // string * int: opakuje string int-krat
                    printf("LABEL str_int_mul_%ld$\n", counter);
                    printf("ISINT GF@binop_is_int_2 GF@binop_op2\n");
                    printf("JUMPIFNEQ type_err_%ld$ GF@binop_is_int_2 bool@true\n", counter);
                    printf("FLOAT2INT GF@binop_int_op2 GF@binop_op2\n");

                    printf("LT GF@binop_tmp GF@binop_int_op2 int@0\n");
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_tmp bool@true\n", counter);

                    printf("MOVE GF@binop_res string@\n");
                    printf("MOVE GF@binop_i int@0\n");
                    printf("LABEL str_int_loop_%ld$\n", counter);
                    printf("JUMPIFEQ str_int_done_%ld$ GF@binop_i GF@binop_int_op2\n", counter);
                    printf("CONCAT GF@binop_res GF@binop_res GF@binop_op1\n");
                    printf("ADD GF@binop_i GF@binop_i int@1\n");
                    printf("JUMP str_int_loop_%ld$\n", counter);
                    printf("LABEL str_int_done_%ld$\n", counter);
                    printf("PUSHS GF@binop_res\n");
                    printf("JUMP mul_end_%ld$\n", counter);

                    // int * string: opakuje string int-krat
                    printf("LABEL int_str_mul_%ld$\n", counter);
                    printf("ISINT GF@binop_is_int_1 GF@binop_op1\n");
                    printf("JUMPIFNEQ type_err_%ld$ GF@binop_is_int_1 bool@true\n", counter);
                    printf("FLOAT2INT GF@binop_int_op1 GF@binop_op1\n");

                    printf("LT GF@binop_tmp GF@binop_int_op1 int@0\n");
                    printf("JUMPIFEQ type_err_%ld$ GF@binop_tmp bool@true\n", counter);

                    printf("MOVE GF@binop_res string@\n");
                    printf("MOVE GF@binop_i int@0\n");
                    printf("LABEL int_str_loop_%ld$\n", counter);
                    printf("JUMPIFEQ int_str_done_%ld$ GF@binop_i GF@binop_int_op1\n", counter);
                    printf("CONCAT GF@binop_res GF@binop_res GF@binop_op2\n");
                    printf("ADD GF@binop_i GF@binop_i int@1\n");
                    printf("JUMP int_str_loop_%ld$\n", counter);
                    printf("LABEL int_str_done_%ld$\n", counter);
                    printf("PUSHS GF@binop_res\n");
                    printf("JUMP mul_end_%ld$\n", counter);

                    printf("LABEL type_err_%ld$\n", counter);
                    printf("EXIT int@26\n");

                    printf("LABEL mul_end_%ld$\n", counter);
                    break;
                }
                case TOKEN_PLUS: {
                    unsigned long int counter = new_label_id();
                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");

                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Kontrola na nil
                    printf("JUMPIFEQ str_add_error%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ str_add_error%ld$ GF@binop_type2 string@nil\n", counter);

                    // Kontrola na bool
                    printf("JUMPIFEQ str_add_error%ld$ GF@binop_type1 string@bool\n", counter);
                    printf("JUMPIFEQ str_add_error%ld$ GF@binop_type2 string@bool\n", counter);

                    // Typy musia byt rovnake
                    printf("JUMPIFNEQ str_add_error%ld$ GF@binop_type1 GF@binop_type2\n", counter);

                    // Ak je string, pouzije CONCAT
                    printf("JUMPIFEQ str_add%ld$ GF@binop_type1 string@string\n", counter);
                    // Kontrola ci su to cisla
                    printf("JUMPIFNEQ str_add_error%ld$ GF@binop_type1 string@float\n", counter);

                    // Inak scitanie cisel
                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("ADDS\n");
                    printf("JUMP plus_end%ld$\n", counter);

                    printf("LABEL str_add%ld$\n", counter);
                    printf("CONCAT GF@binop_res GF@binop_op1 GF@binop_op2\n");
                    printf("PUSHS GF@binop_res\n");
                    printf("JUMP plus_end%ld$\n", counter);

                    printf("LABEL str_add_error%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL plus_end%ld$\n", counter);
                    break;
                }
                case TOKEN_MINUS: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Kontrola na nepovolene typy (string, bool, nil)
                    printf("JUMPIFEQ minus%ld$ GF@binop_type1 string@string\n", counter);
                    printf("JUMPIFEQ minus%ld$ GF@binop_type1 string@bool\n", counter);
                    printf("JUMPIFEQ minus%ld$ GF@binop_type1 string@nil\n", counter);

                    printf("JUMPIFEQ minus%ld$ GF@binop_type2 string@string\n", counter);
                    printf("JUMPIFEQ minus%ld$ GF@binop_type2 string@bool\n", counter);
                    printf("JUMPIFEQ minus%ld$ GF@binop_type2 string@nil\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("SUBS\n");
                    printf("JUMP minus_end%ld$\n", counter);

                    printf("LABEL minus%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL minus_end%ld$\n", counter);
                    break;
                }
                case TOKEN_DIV: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Obe hodnoty musia byt float
                    printf("JUMPIFNEQ div%ld$ GF@binop_type1 string@float\n", counter);
                    printf("JUMPIFNEQ div%ld$ GF@binop_type2 string@float\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("DIVS\n");
                    printf("JUMP div_end%ld$\n", counter);

                    printf("LABEL div%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL div_end%ld$\n", counter);
                    break;
                }
                case TOKEN_LT: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // nil nemoze byt porovnavany s <
                    printf("JUMPIFEQ lt%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ lt%ld$  GF@binop_type2 string@nil\n", counter);
                    // Typy musia byt rovnake
                    printf("JUMPIFNEQ lt%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL lt_continue%ld$\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("LTS\n");
                    printf("JUMP lt_end%ld$\n", counter);

                    printf("LABEL lt%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL lt_end%ld$\n", counter);
                    break;
                }
                case TOKEN_GT: {
                    unsigned long int counter = new_label_id();
                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // nil nemoze byt porovnavany s >
                    printf("JUMPIFEQ gt%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ gt%ld$  GF@binop_type2 string@nil\n", counter);
                    // Typy musia byt rovnake
                    printf("JUMPIFNEQ gt%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL gt_continue%ld$\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("GTS\n");
                    printf("JUMP gt_end%ld$\n", counter);

                    printf("LABEL gt%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL gt_end%ld$\n", counter);
                    break;
                }
                case TOKEN_EQ: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");

                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Ak je aspon jeden operand nil, povolime porovnanie
                    printf("JUMPIFEQ eq_continue%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ eq_continue%ld$  GF@binop_type2 string@nil\n", counter);
                    // Inak musia byt typy rovnake
                    printf("JUMPIFNEQ eq%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL eq_continue%ld$\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("EQS\n");
                    printf("JUMP eq_end%ld$\n", counter);

                    printf("LABEL eq%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL eq_end%ld$\n", counter);
                    break;
                }
                case TOKEN_NEQ: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");

                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");

                    // Ak je aspon jeden operand nil, povolime porovnanie
                    printf("JUMPIFEQ neq_continue%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ neq_continue%ld$  GF@binop_type2 string@nil\n", counter);
                    // Inak musia byt typy rovnake
                    printf("JUMPIFNEQ neq%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL neq_continue%ld$\n", counter);

                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("EQS\n");
                    printf("NOTS\n");
                    printf("JUMP neq_end%ld$\n", counter);

                    printf("LABEL neq%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL neq_end%ld$\n", counter);
                    break;
                }
                case TOKEN_GE: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");
                    // nil nemoze byt porovnavanz s >=
                    printf("JUMPIFEQ ge%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ ge%ld$  GF@binop_type2 string@nil\n", counter);
                    // Typy musia byt rovnake
                    printf("JUMPIFNEQ ge%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL ge_continue%ld$\n", counter);

                    // >= implementovane ako NOT(a < b)
                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("LTS\n");
                    printf("NOTS\n");
                    printf("JUMP ge_end%ld$\n", counter);

                    printf("LABEL ge%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL ge_end%ld$\n", counter);
                    break;
                }
                case TOKEN_LE: {
                    unsigned long int counter = new_label_id();

                    printf("POPS GF@binop_op2\n");
                    printf("POPS GF@binop_op1\n");
                    printf("TYPE GF@binop_type1 GF@binop_op1\n");
                    printf("TYPE GF@binop_type2 GF@binop_op2\n");
                    // nil nemoze byt porovnavany s <=
                    printf("JUMPIFEQ le%ld$ GF@binop_type1 string@nil\n", counter);
                    printf("JUMPIFEQ le%ld$  GF@binop_type2 string@nil\n", counter);
                    // Typy musia byt rovnake
                    printf("JUMPIFNEQ le%ld$ GF@binop_type1 GF@binop_type2\n", counter);
                    printf("LABEL le_continue%ld$\n", counter);

                    // <= implementovane ako NOT(a > b)
                    printf("PUSHS GF@binop_op1\n");
                    printf("PUSHS GF@binop_op2\n");
                    printf("GTS\n");
                    printf("NOTS\n");
                    printf("JUMP le_end%ld$\n", counter);

                    printf("LABEL le%ld$\n", counter);
                    printf("EXIT int@26\n");
                    printf("LABEL le_end%ld$\n", counter);
                    break;
                }
            }
            break;
        case AST_EX_BOOL:
            // Pushnutie boolean hodnoty na stack
            if (expression->ast.ex_bool.value == true) {
                printf("PUSHS bool@true\n");
            } else {
                printf("PUSHS bool@false\n");
            }
            break;
        case AST_GETTER: {
            // Volanie getter funkcie
            printf("CALL %s$getter\n", expression->ast.getter.name);
            break;
        }
        case AST_SETTER: {
            // Vyhodnotenie a pushnutie argumentov pre setter
            for (AstList *arguments = expression->ast.ex_func_call.args; arguments != NULL; arguments = arguments->next) {
                code_gen_expression(arguments->node);
            }
            // Volanie setter funkcie
            printf("CALL %s$setter\n", expression->ast.setter.name);
            break;
        }
        case AST_EX_FUNC_CALL: {
            // Spocitanie poctu parametrov pre spravny label funkcie
            int param_count = 0;
            for (AstList *p = expression->ast.ex_func_call.args; p != NULL; p = p->next) {
                param_count++;
            }
            // Vyhodnotenie a pushnutie argumentov na stack
            AstList *arguments = expression->ast.ex_func_call.args;
            for (; arguments != NULL; arguments = arguments->next) {
                code_gen_expression(arguments->node);
            }
            // Rozlisenie typu volania funkcie
            if (strncmp(expression->ast.ex_func_call.name, "Ifj.", 4) == 0) {
                // Volanie vstavanej Ifj funkcie
                printf("CALL Ifj_%s$\n", expression->ast.ex_func_call.name + 4);
            } else if (expression->ast.ex_func_call.isGetter) {
                // Volanie getter funkcie
                printf("CALL %s$getter\n", expression->ast.ex_func_call.name);
            } else if (expression->ast.ex_func_call.isSetter) {
                // Volanie setter funkcie
                printf("CALL %s$setter\n", expression->ast.ex_func_call.name);
            } else {
                // Volanie standardnej funkcie s poctom parametrov
                printf("CALL %s$%d\n", expression->ast.ex_func_call.name, param_count);
            }
            break;
        }
        case AST_EX_GID:
            // Pushnutie globalnej premennej na stack
            printf("PUSHS GF@%s\n", expression->ast.ex_gid.name);
            break;
        case AST_EX_ID:
            // Pushnutie lokalnej premennej na stack (s hlbkou scope)
            printf("PUSHS LF@%s%d\n", expression->ast.ex_id.name, expression->ast.ex_id.varDepth);
            break;
        case AST_EX_NULL:
            // Pushnutie nil hodnoty na stack
            printf("PUSHS nil@nil\n");
            break;
        case AST_EX_NUM:
            // Pushnutie numerickej hodnoty na stack (hexadecimalny float format)
            printf("PUSHS float@%a\n", expression->ast.ex_num.value);
            break;
        case AST_EX_STRING:
            // Pushnutie stringovej hodnoty na stack s escape sekvenciami
            printf("PUSHS string@");
            escape_sequence(expression);
            printf("\n");
            break;
        default:
            break;
    }
}
