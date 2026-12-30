/* O estado do programa e o que cada tecla faz. C portável, sem nada da placa. Texto em Latin-1, como o da tela. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "teclas.h"
#define APP_TEXTO 240 /* letras */
#define APP_HIST 8
enum { E_PRONTO, E_LENDO, E_FALANDO, E_ERRO };
enum { A_NADA, A_FALA, A_PARA, A_AJUSTE }; /* A_AJUSTE: voz, idioma, velocidade ou volume mudou */
typedef struct {
    char texto[APP_TEXTO + 1];
    int n, cursor;
    uint8_t morta; /* acento esperando a letra */
    bool falada;   /* a frase já foi falada: a próxima letra começa outra */
    bool ajuda;
    uint8_t voz, idioma, vel, vol; /* vel em décimos: 5..20; vol 0..10 */
    char hist[APP_HIST][APP_TEXTO + 1], rascunho[APP_TEXTO + 1];
    int nhist, hpos; /* hpos -1: no rascunho */
    /* escrito por quem cuida da voz */
    uint8_t estado;
    float feito; /* 0..1 */
    int bateria;
} app;
void app_init(app *a);
int app_tecla(app *a, evento e);
void app_utf8(const app *a, char *o, int max); /* max >= 2 * APP_TEXTO + 1 */
