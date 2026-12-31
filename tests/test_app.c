/* Testes de PC: teclado, editor, acentos e tela. ./test_app PASTA grava também as telas em PASTA/*.ppm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "tela.h"
static int erros;
#define OK(c) do { if (!(c)) { printf("ERRO linha %d: %s\n", __LINE__, #c); erros++; } } while (0)
static int k(app *a, int t, int mod) { return app_tecla(a, (evento){(uint16_t)t, (uint8_t)mod}); }
static void digita(app *a, const char *s) { while (*s) k(a, (uint8_t)*s++, 0); }
static const char *u8(const app *a) { static char o[2 * APP_TEXTO + 1]; app_utf8(a, o, sizeof o); return o; }
static void foto(const app *a, const char *dir, const char *nome) {
    static uint16_t px[TELA_W * TELA_H], f[TELA_W * TELA_H];
    char c[300];
    tela_faixa(a, true, 0, TELA_H, px);
    for (int y = 0; y < TELA_H; y += 27) tela_faixa(a, true, y, 27, f + y * TELA_W); /* faixas = inteira */
    OK(!memcmp(px, f, sizeof px));
    if (!dir) return;
    snprintf(c, sizeof c, "%s/%s.ppm", dir, nome);
    FILE *o = fopen(c, "wb");
    fprintf(o, "P6 %d %d 255\n", TELA_W, TELA_H);
    for (int i = 0; i < TELA_W * TELA_H; i++) {
        const int p = (px[i] << 8 | px[i] >> 8) & 0xFFFF;
        fputc((p >> 11) * 255 / 31, o), fputc((p >> 5 & 63) * 255 / 63, o), fputc((p & 31) * 255 / 31, o);
    }
    fclose(o);
}
int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : 0;
    static app a;
    /* acentos */
    app_init(&a);
    a.bateria = 87;
    foto(&a, dir, "1-vazia");
    digita(&a, "Ol'a, voc^e est'a a`i? N~ao, a'c~ao d'''agua ~~ ^ x");
    OK(!strcmp(u8(&a), "Olá, você está a`i? Não, ação d'água ~ ^x") || !printf("[%s]\n", u8(&a)));
    app_init(&a);
    digita(&a, "it"); k(&a, '\'', 0);
    OK(a.morta == '\'' && a.n == 2);
    k(&a, 's', 0);
    OK(!strcmp(a.texto, "it's"));
    k(&a, '~', 0), k(&a, T_APAGA, 0);
    OK(!a.morta && a.n == 4);
    a.idioma = 1;
    digita(&a, "'o");
    OK(!strcmp(a.texto, "it's'o"));
    /* tecla alt */
    app_init(&a);
    digita(&a, "ma"), k(&a, T_ALT, 0), k(&a, T_ALT, 0);
    OK(!strcmp(u8(&a), "mã"));
    for (int i = 0; i < 3; i++) k(&a, T_ALT, 0);
    OK(!strcmp(a.texto, "ma"));
    /* cursor e apagar */
    digita(&a, "r azul"), k(&a, ',', M_FN), k(&a, T_APAGA, 0);
    OK(!strcmp(a.texto, "mar azl") && a.cursor == 6);
    k(&a, '/', M_FN), k(&a, '/', M_FN), k(&a, T_APAGA, M_FN);
    OK(!strcmp(a.texto, "mar ") && a.cursor == 4);
    k(&a, '`', M_FN);
    OK(a.n == 0 && a.cursor == 0 && k(&a, T_ENTER, 0) == A_NADA);
    digita(&a, "   ");
    OK(k(&a, T_ENTER, 0) == A_NADA);
    /* fala, frase nova e histórico */
    app_init(&a);
    digita(&a, "um");
    OK(k(&a, T_ENTER, 0) == A_FALA && a.falada && k(&a, T_ENTER, 0) == A_FALA && a.nhist == 1);
    digita(&a, "dois");
    OK(!strcmp(a.texto, "dois") && !a.falada && k(&a, T_ENTER, 0) == A_FALA);
    digita(&a, "tr^e");
    k(&a, ';', M_FN), k(&a, ';', M_FN), k(&a, ';', M_FN);
    OK(!strcmp(a.texto, "um"));
    k(&a, '.', M_FN);
    OK(!strcmp(a.texto, "dois"));
    k(&a, '.', M_FN), k(&a, '.', M_FN);
    OK(!strcmp(u8(&a), "trê"));
    for (int i = 0; i < 12; i++) { char t[8]; snprintf(t, 8, "f%d", i); k(&a, '`', M_FN); digita(&a, t); k(&a, T_ENTER, 0); }
    OK(a.nhist == APP_HIST && !strcmp(a.hist[0], "f11") && !strcmp(a.hist[7], "f4"));
    k(&a, ';', M_FN), k(&a, ';', M_FN), k(&a, ';', M_FN), k(&a, T_ENTER, 0);
    OK(a.nhist == APP_HIST && !strcmp(a.hist[0], "f9") && !strcmp(a.hist[1], "f11") && !strcmp(a.hist[2], "f10") && !strcmp(a.hist[3], "f8"));
    /* ajustes */
    OK(k(&a, T_TAB, 0) == A_AJUSTE && a.voz == 1 && k(&a, 'l', M_FN) == A_AJUSTE && a.idioma == 1);
    for (int i = 0; i < 30; i++) k(&a, ']', M_FN), k(&a, '-', M_FN);
    OK(a.vel == 20 && a.vol == 0 && k(&a, '-', M_FN) == A_NADA);
    a.estado = E_FALANDO;
    OK(k(&a, '`', M_FN) == A_PARA && a.n);
    /* limite */
    app_init(&a);
    for (int i = 0; i < 300; i++) k(&a, i % 7 ? 'w' : ' ', 0);
    OK(a.n == APP_TEXTO);
    foto(&a, dir, "5-cheia");
    app_init(&a);
    for (int i = 0; i < 300; i++) k(&a, 'w', 0);
    foto(&a, 0, "");
    /* teclado: repique, shift, repetição */
    static teclas t;
    evento e[5];
    uint32_t ms = 0;
    teclas_init(&t);
    OK(teclas_le(&t, TECLA(1, 1), ms += 10, e, 5) == 0 && teclas_le(&t, 0, ms += 10, e, 5) == 0); /* ruído */
    teclas_le(&t, TECLA(1, 1), ms += 10, e, 5);
    OK(teclas_le(&t, TECLA(1, 1), ms += 10, e, 5) == 1 && e[0].tecla == 'q');
    int n = 0;
    for (int i = 0; i < 60; i++) n += teclas_le(&t, TECLA(1, 1), ms += 10, e, 5);
    OK(n >= 4 && n <= 6);
    for (int i = 0; i < 3; i++) teclas_le(&t, TECLA(2, 1), ms += 10, e, 5);
    teclas_le(&t, TECLA(2, 1) | TECLA(0, 0), ms += 10, e, 5);
    OK(teclas_le(&t, TECLA(2, 1) | TECLA(0, 0), ms += 10, e, 5) == 1 && e[0].tecla == '~' && e[0].mod == M_SHIFT);
    /* telas */
    app_init(&a);
    a.bateria = 87;
    digita(&a, "A consulta ficou para quinta-feira, `as 15h45. O valor 'e R$ 1.280,50, j'a com desconto. Voc^e precisa levar o cart");
    k(&a, '~', 0);
    foto(&a, dir, "2-digitando");
    digita(&a, "ao."), k(&a, T_ENTER, 0);
    a.estado = E_FALANDO, a.feito = 0.4f;
    foto(&a, dir, "3-falando");
    k(&a, 'h', M_FN);
    foto(&a, dir, "4-ajuda");
    OK(k(&a, 'l', M_FN) == A_AJUSTE && a.ajuda && a.idioma == 1);
    foto(&a, dir, "7-ajuda-ingles");
    k(&a, 'h', M_FN);
    OK(!a.ajuda && a.idioma == 1);
    app_init(&a);
    a.bateria = 86, a.voz = 1, a.vel = 12;
    k(&a, 'l', M_FN);
    foto(&a, dir, "8-vazia-ingles");
    a.estado = E_ERRO;
    foto(&a, dir, "9-erro-ingles");
    a.estado = E_PRONTO;
    digita(&a, "It's 2:30 p.m. and the bus leaves in 15 minutes.");
    foto(&a, dir, "10-digitando-ingles");
    k(&a, T_ENTER, 0);
    a.estado = E_FALANDO, a.feito = 0.7f;
    foto(&a, dir, "6-ingles");
    puts(erros ? "FALHOU" : "ok");
    return erros != 0;
}
