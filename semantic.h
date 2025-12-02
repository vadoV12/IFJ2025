/**
 * 
 * @brief Hlavickovy subor pre semanticku analyzu
 * 
 * Tento modul zabezpecuje kontrolu semantickej spravnosti AST stromu
 * pred generovanim finalneho kodu. Vykonava typove kontroly, overenie
 * parametrov funkcii a semanticke pravidla jazyka IFJ25.
 * 
 * Filip Krajcovic (xkrajcf00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "error.h"
#include "parser.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Odvodi datovy typ z AST vyrazu
 * 
 * Analyzuje AST vyraz a urcuje jeho vysledny datovy typ na zaklade
 * typu operandov, literalov a volani funkcii.
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param expr AST uzol reprezentujuci vyraz
 * @return DataType Odvodeny datovy typ vyrazu
 */
DataType inferTypeFromExpression(Parser *p, Ast *expr);

/**
 * @brief Kontroluje semanticku spravnost binarnej operacie
 * 
 * Overuje ci su typy operandov kompatibilne s danou binarnou operaciou.
 * Kontroluje aritmeticke operacie, porovnavania a logicke operatory.
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param op Token reprezentujuci typ operatora (napr. TOKEN_PLUS, TOKEN_LT)
 * @param left Lavy operand binarnej operacie
 * @param right Pravy operand binarnej operacie
 * @return error_code NO_ERROR pri uspesnej kontrole, prislusny error kod inak
 */
error_code check_binary_operation(Parser *p, int op, Ast *left, Ast *right);

/**
 * @brief Kontroluje priradenie hodnoty do premennej
 * 
 * Overuje typovu kompatibilitu pri priradomvani vyrazu do premennej.
 * Aktualizuje typ premennej v tabulke symbolov.
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param targetName Nazov cielovej premennej
 * @param source AST uzol reprezentujuci zdrojovy vyraz
 * @return error_code NO_ERROR pri uspesnej kontrole, SEM_UNDEFINED_ERROR ak premenna neexistuje
 */
error_code check_assignment_operation(Parser *p, const char *targetName, Ast *source);

/**
 * @brief Kontroluje volanie getter funkcie
 * 
 * Overuje existenciu getter metody v tabulke symbolov.
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param getterName Nazov getter funkcie
 * @return error_code NO_ERROR ak getter existuje, SEM_UNDEFINED_ERROR inak
 */
error_code check_getter_call(Parser *p, const char *getterName);

/**
 * @brief Kontroluje volanie setter funkcie
 * 
 * Overuje existenciu setter metody a spravny pocet argumentov (vzdy 1).
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param setterName Nazov setter funkcie
 * @param argCount Pocet poskytnutych argumentov
 * @return error_code NO_ERROR pri uspesnej kontrole, prislusny error kod inak
 */
error_code check_setter_call(Parser *p, const char *setterName, int argCount);

/**
 * @brief Kontroluje pocet parametrov pri volani funkcie
 * 
 * Overuje ci sa pocet argumentov pri volani funkcie zhoduje s deklarovanym
 * poctom parametrov. Rozlisuje medzi funkciami, gettermi a settermi.
 * 
 * @param p Ukazatel na parser obsahujuci tabulku symbolov
 * @param funcName Nazov funkcie
 * @param argCount Pocet argumentov pri volani
 * @return error_code NO_ERROR pri zhode, STATIC_SEM_PARAM_ERROR pri nezhode, SEM_UNDEFINED_ERROR ak funkcia neexistuje
 */
error_code check_parameter_count(Parser *p, const char *funcName, int argCount);

/**
 * @brief Kontroluje vsetky volania funkcii v AST strome
 * 
 * Hlavna funkcia pre semanticku kontrolu celeho AST. Prechadzda strom
 * a kontroluje kazde volanie funkcie, priradenie, binarnu operaciu atd.
 * 
 * @param p Ukazatel na parser s kompletnym AST stromom
 * @return error_code NO_ERROR ak su vsetky kontroly uspesne, prislusny error kod pri chybe
 */
error_code check_all_function_calls(Parser *p);

/**
 * @brief Vypise chybovu spravu na standardny chybovy vystup
 * 
 * Formatuje a tlaci detailnu chybovu spravu podla typu semantickej chyby.
 * 
 * @param error Kod chyby (SEM_UNDEFINED_ERROR, STATIC_SEM_PARAM_ERROR, atd.)
 * @param details Textovy retazec s doplnujucimi informaciami (nazov symbolu, funkcie, atd.)
 */
void semantic_print_error(error_code error, const char *details);

#endif
