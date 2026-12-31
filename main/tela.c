/* As funções rect, mix e text vêm de installer/firmware/main/ui.c do Pingo edge (SemFence). */
#include <stdio.h>
#include <string.h>
#include "font.h"
#include "tela.h"
#define RGB(r, g, b) (uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3)
#define FUNDO RGB(10, 21, 32)
#define PAINEL RGB(20, 38, 58)
#define TINTA RGB(232, 236, 240)
#define FRACA RGB(154, 167, 182)
#define DICA RGB(96, 118, 142)
#define VERDE RGB(94, 214, 196)
#define AMBAR RGB(255, 190, 84)
#define VERM RGB(255, 110, 100)
#define COLS 29
#define LINHAS 5
#define TOPO 21
#define PASSO 17
typedef struct {
    uint16_t *p;
    int y0, h;
} faixa;
static void rect(faixa *s, int x, int y, int w, int h, uint16_t c) {
    for (int j = y < s->y0 ? s->y0 : y; j < y + h && j < s->y0 + s->h; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < TELA_W; i++) s->p[(j - s->y0) * TELA_W + i] = c;
}
static uint16_t mix(uint16_t b, uint16_t f, int a) { /* a: 0..15 */
    const int r = ((b >> 11) * (15 - a) + (f >> 11) * a) / 15, l = ((b & 31) * (15 - a) + (f & 31) * a) / 15,
              g = ((b >> 5 & 63) * (15 - a) + (f >> 5 & 63) * a) / 15;
    return (uint16_t)(r << 11 | g << 5 | l);
}
static int text(faixa *s, int x, int y, const char *t, int n, uint16_t c) { /* n < 0: até o fim */
    for (; *t && n; t++, n--, x += FONT_S_W) {
        int k = (uint8_t)*t;
        k = k >= 160 ? k - 160 + 95 : k >= 32 && k < 127 ? k - 32 : '?' - 32;
        for (int j = 0; j < FONT_S_H; j++) {
            const int yy = y + j - s->y0;
            if (yy < 0 || yy >= s->h) continue;
            for (int i = 0; i < FONT_S_W; i++) {
                const int o = j * FONT_S_W + i, v = FONT_S[k][o >> 1], a = o & 1 ? v >> 4 : v & 15;
                if (!a || x + i < 0 || x + i >= TELA_W) continue;
                uint16_t *d = &s->p[yy * TELA_W + x + i];
                *d = mix(*d, c, a);
            }
        }
    }
    return x;
}
static int direita(faixa *s, int x, int y, const char *t, uint16_t c) {
    x -= 8 * (int)strlen(t);
    text(s, x, y, t, -1, c);
    return x;
}
/* quebra nos espaços; devolve o fim da linha que começa em i */
static int quebra(const char *t, int n, int i) {
    if (n - i < COLS) return n;
    int k = i + COLS;
    while (k > i && t[k - 1] != ' ') k--;
    return k > i ? k : i + COLS;
}
static void ajuda(faixa *s, int en) {
    /* o outro idioma vai escrito no nome dele, para quem não lê o da tela */
    static const char *const L[2][9][2] = {
        {{"enter", "fala"}, {"fn `", "para / apaga tudo"}, {"tab", "voz"}, {"fn L", "portugu\xEAs / English"}, {"fn - =", "volume"},
         {"fn [ ]", "velocidade"}, {"fn ; .", "frases faladas"}, {"' ` ~ ^", "acento + letra"}, {"alt", "troca acento: a \xE1 \xE3 \xE2"}},
        {{"enter", "speak"}, {"fn `", "stop / clear all"}, {"tab", "voice"}, {"fn L", "English / portugu\xEAs"}, {"fn - =", "volume"},
         {"fn [ ]", "speed"}, {"fn ; .", "past sentences"}, {"fn , /", "move cursor"}, {"alt", "accents: a \xE1 \xE3 \xE2"}}};
    for (int i = 0; i < 9; i++) {
        const int y = i < 8 ? i * 15 : 119;
        text(s, 4, y, L[en][i][0], -1, AMBAR);
        text(s, 66, y, L[en][i][1], -1, TINTA);
    }
}
void tela_faixa(const app *a, bool pisca, int y0, int h, uint16_t *px) {
    faixa st = {px, y0, h}, *s = &st;
    const int en = a->idioma != 0; /* a tela acompanha o idioma falado */
    char t[32];
    rect(s, 0, 0, TELA_W, TELA_H, FUNDO);
    if (a->ajuda) {
        ajuda(s, en);
        goto fim;
    }
    /* topo: idioma, voz, velocidade, bateria */
    rect(s, 0, 0, TELA_W, 18, PAINEL);
    int x = text(s, 4, 1, en ? "EN" : "PT", -1, VERDE);
    x = text(s, x + 8, 1, a->voz ? (en ? "male" : "masculina") : en ? "female" : "feminina", -1, TINTA);
    snprintf(t, sizeof t, "%d%c%dx", a->vel / 10, en ? '.' : ',', a->vel % 10);
    text(s, x + 8, 1, t, -1, a->vel == 10 ? FRACA : AMBAR);
    if (a->bateria >= 0) {
        snprintf(t, sizeof t, "%d%%", a->bateria);
        direita(s, TELA_W - 4, 1, t, a->bateria <= 15 ? VERM : FRACA);
    }
    /* texto, com o cursor sempre à vista */
    int ini[APP_TEXTO + 2], nl = 0, lc = 0;
    for (int i = 0;;) {
        ini[nl++] = i;
        const int f = quebra(a->texto, a->n, i);
        if (f >= a->n) break;
        i = f;
    }
    ini[nl] = a->n;
    while (lc + 1 < nl && a->cursor >= ini[lc + 1]) lc++;
    int prim = lc >= LINHAS ? lc - LINHAS + 1 : 0;
    const uint16_t cor = a->falada ? FRACA : TINTA;
    if (!a->n && !a->morta) text(s, 4, TOPO, en ? "Type and press enter" : "Digite e aperte enter", -1, DICA);
    for (int l = prim; l < nl && l < prim + LINHAS; l++)
        text(s, 4, TOPO + (l - prim) * PASSO, a->texto + ini[l], ini[l + 1] - ini[l], cor);
    const int cx = 4 + (a->cursor - ini[lc]) * 8, cy = TOPO + (lc - prim) * PASSO;
    if (a->morta) {
        rect(s, cx, cy, 8, 16, PAINEL);
        t[0] = (char)a->morta, t[1] = 0;
        text(s, cx, cy, t, 1, AMBAR);
    } else if (pisca && !a->falada)
        rect(s, cx, cy, 2, 16, AMBAR);
    /* embaixo: andamento, estado e volume */
    const bool fala = a->estado == E_LENDO || a->estado == E_FALANDO;
    rect(s, 0, 110, TELA_W, 3, PAINEL);
    if (fala) rect(s, 0, 110, (int)(TELA_W * a->feito), 3, AMBAR);
    static const char *const NOME[2][4] = {{"Pronto", "Lendo", "Falando", "Texto longo demais"},
                                         {"Ready", "Reading", "Speaking", "Text too long"}};
    static const uint16_t COR[] = {VERDE, AMBAR, AMBAR, VERM};
    x = text(s, 4, 117, NOME[en][a->estado], -1, COR[a->estado]);
    if (a->estado == E_PRONTO && a->n > APP_TEXTO - 40) {
        snprintf(t, sizeof t, "%d/%d", a->n, APP_TEXTO);
        text(s, x + 8, 117, t, -1, a->n == APP_TEXTO ? VERM : FRACA);
    } else if (a->estado == E_PRONTO)
        text(s, x + 8, 117, en ? "fn H help" : "fn H ajuda", -1, DICA);
    snprintf(t, sizeof t, "vol %d", a->vol);
    direita(s, TELA_W - 4, 117, t, a->vol ? FRACA : VERM);
fim:
    for (int i = 0; i < TELA_W * h; i++) px[i] = (uint16_t)(px[i] << 8 | px[i] >> 8);
}
