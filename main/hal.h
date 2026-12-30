/* O que o programa precisa da placa. hal_cardputer.cpp: Cardputer e Cardputer ADV; hal_emulador.c: QEMU. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
const char *hal_init(void);             /* devolve o nome da placa */
uint64_t hal_teclas(void);              /* bit linha*14+coluna: tecla apertada */
bool hal_botao(void);                   /* botão G0 */
int hal_bateria(void);                  /* 0..100, ou -1 */
void hal_desenha(int y, int h, const uint16_t *px); /* 240*h pontos, RGB565 com o byte alto primeiro */
void hal_volume(int v);                 /* 0..10 */
/* áudio de 24 kHz, 16 bits, mono. Só a tarefa da voz chama estas quatro */
void hal_som(const int16_t *pcm, int n); /* n <= 240; espera se a fila estiver cheia */
void hal_som_fim(void);                 /* manda tocar o resto */
void hal_som_para(void);                /* corta já */
bool hal_som_tocando(void);
int hal_som_falhas(void);               /* vezes que a fila secou desde a última chamada */
#ifdef __cplusplus
}
#endif
