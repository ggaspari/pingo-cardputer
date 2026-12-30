/* Teclado do Cardputer: das teclas apertadas para eventos, com filtro de repique e repetição. C portável. */
#pragma once
#include <stdint.h>
enum { T_ENTER = 0x100, T_TAB, T_APAGA, T_ALT, T_FN, T_SHIFT, T_CTRL, T_OPT };
enum { M_FN = 1, M_SHIFT = 2, M_CTRL = 4 };
typedef struct {
    uint16_t tecla; /* caractere, já com o shift, ou T_... */
    uint8_t mod;
} evento;
typedef struct {
    uint64_t cru, firme;
    uint32_t repete; /* quando repetir */
    int ultima;      /* tecla que repete, -1: nenhuma */
} teclas;
#define TECLA(l, c) (1ull << ((l) * 14 + (c)))
void teclas_init(teclas *t);
/* chame a cada ~10 ms; devolve quantos eventos escreveu em e (até max) */
int teclas_le(teclas *t, uint64_t mapa, uint32_t ms, evento *e, int max);
