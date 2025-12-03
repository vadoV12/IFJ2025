// - - - ---------------- utils.h -------------------- - - -
// Projekt: Implementacia kompilatora pre jazyk IFJ25
// Autor: Filip Krajcovic (xkrajcf00)

/**
 * Pomocne utility funkcie pre pracu s retazcami
 *
 * Deklaracie nahradnych funkcii pre strdup a asprintf.
 */

#ifndef UTILS_H
#define UTILS_H

#include <stdlib.h>
#include <stdarg.h>

/**
 * @brief Vytvori duplikat retazca (nahrada za strdup)
 * @param str Zdrojovy retazec na duplikovanie (moze byt NULL)
 * @return Ukazovatel na novo alokovany retazec, alebo NULL pri chybe
 */
char *func_strdup(const char *str);

/**
 * @brief Formatovany vypis do dynamicky alokovaneho retazca (nahrada za asprintf)
 * @param strp Ukazovatel na ukazovatel, kde bude ulozeny vysledny retazec
 * @param format Formatovaci retazec (ako pri printf)
 * @param ... Variabilny pocet argumentov podla formatovacieho retazca
 * @return Pocet zapisanych znakov (bez '\0'), alebo -1 pri chybe
 */
int func_asprintf(char **strp, const char *format, ...);

#endif
