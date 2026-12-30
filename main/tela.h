/* Desenha a tela de 240x135 em faixas. C portável: o teste do PC gera as mesmas imagens. */
#pragma once
#include "app.h"
#define TELA_W 240
#define TELA_H 135
void tela_faixa(const app *a, bool pisca, int y0, int h, uint16_t *px); /* RGB565, byte alto primeiro */
