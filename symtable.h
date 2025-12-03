// Riesenie IFJ, 23.9.2025
// Autor: Andrej Vadovsky,xvadova00,FIT
// Projekt: Implementacia tabulky symbolov
// htab.h -- rozhranie kniznice htab (riesenie IJC-DU2)
// Licencia: ziadna (Public domain)
#ifndef HTAB_H
#define HTAB_H
#include <string.h>   // size_t
#include <stdbool.h>  // bool
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>

typedef struct htab htab_t;  

// Typy:
typedef const char *htab_key_t;  // typ kluca
typedef unsigned htab_value_t;   // typ hodnoty

// Dvojica dat v tabulke:
typedef struct htab_pair {
    htab_key_t key;      // kluc
    htab_value_t value;  // asociovana hodnota
} htab_pair_t;           // typedef podla zadania

/**
 * @brief Rozptylovacia (hash) funkcia
 * @param str Retazec na vypocet hash hodnoty
 * @return size_t Hash hodnota retazca
 */
size_t htab_hash_function(htab_key_t str);

/**
 * @brief Inicializuje hash tabulku
 * @param n Pocet bucketov v tabulke
 * @return htab_t* Ukazatel na vytvorenu tabulku, NULL pri chybe
 */
htab_t *htab_init(size_t n);

/**
 * @brief Vrati pocet zaznamov v tabulke
 * @param t Ukazatel na hash tabulku
 * @return size_t Pocet prvkov ulozenych v tabulke
 */
size_t htab_size(const htab_t *t);

/**
 * @brief Vrati velkost pola bucketov
 * @param t Ukazatel na hash tabulku
 * @return size_t Pocet bucketov v tabulke
 */
size_t htab_bucket_count(const htab_t *t);

/**
 * @brief Vyhlada zaznam v tabulke
 * @param t Ukazatel na hash tabulku
 * @param key Kluc hladaneho zaznamu
 * @return htab_pair_t* Ukazatel na najdeny zaznam, NULL ak neexistuje
 */
htab_pair_t *htab_find(htab_t *t, htab_key_t key);

/**
 * @brief Vyhlada alebo prida zaznam do tabulky
 *
 * Ak zaznam s danym klucom existuje, vrati ho. Inak vytvori novy
 * zaznam s hodnotou 1.
 *
 * @param t Ukazatel na hash tabulku
 * @param key Kluc zaznamu
 * @return htab_pair_t* Ukazatel na najdeny alebo vytvoreny zaznam, NULL pri chybe
 */
htab_pair_t *htab_lookup_add(htab_t *t, htab_key_t key);

/**
 * @brief Odstrani zaznam z tabulky
 * @param t Ukazatel na hash tabulku
 * @param key Kluc zaznamu na odstranenie
 * @return true Ak bol zaznam uspesne odstraneny
 * @return false Ak zaznam nebol najdeny
 */
bool htab_erase(htab_t *t, htab_key_t key);

/**
 * @brief Aplikuje funkciu na vsetky zaznamy v tabulke
 * @param t Ukazatel na hash tabulku
 * @param f Ukazatel na funkciu aplikovanu na kazdy zaznam
 */
void htab_for_each(htab_t *t, void (*f)(htab_pair_t *data));

/**
 * @brief Odstrani vsetky zaznamy z tabulky
 * @param t Ukazatel na hash tabulku
 */
void htab_clear(htab_t *t);

/**
 * @brief Uvolni hash tabulku
 * @param t Ukazatel na hash tabulku
 */
void htab_free(htab_t *t);

#endif  // HTAB_H