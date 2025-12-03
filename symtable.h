// Riesenie IFJ, 23.9.2025
// Autor: Andrej Vadovsky,xvadova00,FIT
// Projekt: Implementacia tabulky symbolov
// htab.h -- rozhranie kniznice htab (riesenie IJC-DU2)
// Licencia: ziadna (Public domain)
// nasledujuce riadky zabrania nasobnemu vlozeniu:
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
typedef struct htab htab_t;  // typedef podla zadania
// Typy:
typedef const char *htab_key_t;  // typ kluca
typedef unsigned htab_value_t;   // typ hodnoty
// Dvojica dat v tabulke:
typedef struct htab_pair {
htab_key_t key;      // kluc
htab_value_t value;  // asociovana hodnota
} htab_pair_t;           // typedef podla zadania
// Rozptylovacia (hash) funkcia (rovnaka pre vsetky tabulky v programe)
// Pokial si v programe definujete rovnaku funkciu, pouzije sa ta vasa.
size_t htab_hash_function(htab_key_t str);
// Funkcie pre pracu s tabulkou:
htab_t *htab_init(size_t n);                // konstruktor tabulky
size_t htab_size(const htab_t *t);          // pocet zaznamov v tabulke
size_t htab_bucket_count(const htab_t *t);  // velkost pola
htab_pair_t *htab_find(htab_t *t, htab_key_t key);  // hladanie
htab_pair_t *htab_lookup_add(htab_t *t, htab_key_t key);
bool htab_erase(htab_t *t, htab_key_t key);  // rusi zadany zaznam
// for_each: prejde vsetky zaznamy a zavola na ne funkciu f
// Pozor: f nesmie menit kluc .key ani pridavat/rusit polozky
void htab_for_each(htab_t *t, void (*f)(htab_pair_t *data));
void htab_clear(htab_t *t);  // rusi vsetky zaznamy
void htab_free(htab_t *t);   // destruktor tabulky
#endif  // HTAB_H