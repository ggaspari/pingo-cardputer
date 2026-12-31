#include <string.h>
#include "app.h"
void app_init(app *a) {
    memset(a, 0, sizeof *a);
    a->vel = 10;
    a->vol = 7;
    a->hpos = -1;
    a->bateria = -1;
}
/* cada linha: a letra e as suas versões, na ordem em que a tecla alt as mostra */
static const char *const VOLTA[] = {"a\xE1\xE3\xE2\xE0", "e\xE9\xEA", "i\xED",  "o\xF3\xF5\xF4", "u\xFA\xFC", "c\xE7", "n\xF1",
                                    "A\xC1\xC3\xC2\xC0", "E\xC9\xCA", "I\xCD", "O\xD3\xD5\xD4", "U\xDA\xDC", "C\xC7", "N\xD1"};
static int gira(uint8_t c) {
    for (unsigned i = 0; i < sizeof VOLTA / sizeof *VOLTA; i++) {
        const char *p = c ? strchr(VOLTA[i], (char)c) : 0;
        if (p) return (uint8_t)(p[1] ? p[1] : VOLTA[i][0]);
    }
    return 0;
}
static int compoe(uint8_t acento, uint8_t c) {
    static const char *const T[] = {"'a\xE1" "e\xE9" "i\xED" "o\xF3" "u\xFA" "c\xE7" "A\xC1" "E\xC9" "I\xCD" "O\xD3" "U\xDA" "C\xC7",
                                    "`a\xE0" "A\xC0", "~a\xE3" "o\xF5" "n\xF1" "A\xC3" "O\xD5" "N\xD1",
                                    "^a\xE2" "e\xEA" "o\xF4" "A\xC2" "E\xCA" "O\xD4"};
    for (int i = 0; i < 4; i++)
        if ((uint8_t)T[i][0] == acento)
            for (const char *p = T[i] + 1; *p; p += 2)
                if ((uint8_t)*p == c) return (uint8_t)p[1];
    return 0;
}
static void insere(app *a, uint8_t c) {
    if (a->n >= APP_TEXTO) return;
    memmove(a->texto + a->cursor + 1, a->texto + a->cursor, a->n - a->cursor + 1);
    a->texto[a->cursor++] = (char)c;
    a->n++;
}
static void tira(app *a, int k) { /* k letras antes do cursor */
    memmove(a->texto + a->cursor - k, a->texto + a->cursor, a->n - a->cursor + 1);
    a->cursor -= k;
    a->n -= k;
}
static void troca(app *a, const char *t) {
    strcpy(a->texto, t);
    a->cursor = a->n = (int)strlen(t);
    a->morta = 0;
    a->falada = false;
}
static void historia(app *a, int d) {
    const int p = a->hpos + d;
    if (p < -1 || p >= a->nhist) return;
    if (a->hpos < 0) strcpy(a->rascunho, a->falada ? "" : a->texto);
    a->hpos = p;
    troca(a, p < 0 ? a->rascunho : a->hist[p]);
}
static void guarda(app *a) {
    int i = 0;
    while (i < a->nhist && strcmp(a->hist[i], a->texto)) i++; /* repetida: volta para o começo */
    if (i == a->nhist && a->nhist < APP_HIST) a->nhist++;
    if (i == APP_HIST) i--;
    memmove(a->hist[1], a->hist[0], i * sizeof a->hist[0]);
    strcpy(a->hist[0], a->texto);
    a->hpos = -1;
}
static bool ocupado(const app *a) { return a->estado == E_LENDO || a->estado == E_FALANDO; }
static int muda(uint8_t *v, int d, int min, int max) {
    const int x = *v + d;
    if (x < min || x > max) return A_NADA;
    *v = (uint8_t)x;
    return A_AJUSTE;
}
static int com_fn(app *a, uint16_t k) {
    switch (k) {
    case '`': case '~':
        if (ocupado(a)) return A_PARA;
        troca(a, "");
        a->hpos = -1;
        break;
    case ';': case ':': historia(a, 1); break;
    case '.': case '>': historia(a, -1); break;
    case ',': case '<':
        a->falada = false;
        if (a->cursor) a->cursor--;
        break;
    case '/': case '?':
        a->falada = false;
        if (a->cursor < a->n) a->cursor++;
        break;
    case T_APAGA: {
        int k2 = a->cursor;
        while (k2 && a->texto[k2 - 1] == ' ') k2--;
        while (k2 && a->texto[k2 - 1] != ' ') k2--;
        tira(a, a->cursor - k2);
        a->falada = false;
        break;
    }
    case '-': case '_': return muda(&a->vol, -1, 0, 10);
    case '=': case '+': return muda(&a->vol, 1, 0, 10);
    case '[': case '{': return muda(&a->vel, -1, 5, 20);
    case ']': case '}': return muda(&a->vel, 1, 5, 20);
    case 'l': case 'L':
        a->idioma ^= 1;
        return A_AJUSTE;
    case 'h': case 'H': a->ajuda = true; break;
    }
    return A_NADA;
}
static void digita(app *a, uint8_t c) {
    if (a->falada) troca(a, "");
    a->hpos = -1;
    if (a->morta) {
        const uint8_t m = a->morta;
        const int x = compoe(m, c);
        a->morta = 0;
        if (x) {
            insere(a, (uint8_t)x);
            return;
        }
        insere(a, m); /* não combina: valem os dois; com espaço ou repetido, só o sinal */
        if (c == ' ' || c == m) return;
    }
    if (!a->idioma && strchr("'`~^", c)) a->morta = c; /* em inglês o ' é apóstrofo */
    else insere(a, c);
}
int app_tecla(app *a, evento e) {
    if (a->ajuda) {
        if (e.mod & M_FN && (e.tecla == 'l' || e.tecla == 'L')) return com_fn(a, e.tecla); /* troca a língua da ajuda */
        a->ajuda = false;
        return A_NADA;
    }
    if (a->estado == E_ERRO) a->estado = E_PRONTO;
    if (e.mod & M_FN && e.tecla != T_ENTER) {
        a->morta = 0;
        return com_fn(a, e.tecla);
    }
    if (e.mod & M_CTRL && e.tecla < 0x100) return A_NADA;
    switch (e.tecla) {
    case T_ENTER:
        a->morta = 0;
        if (strspn(a->texto, " ") == (size_t)a->n) return A_NADA;
        guarda(a);
        a->falada = true;
        a->cursor = a->n;
        return A_FALA;
    case T_TAB:
        a->voz ^= 1;
        return A_AJUSTE;
    case T_APAGA:
        if (a->morta) a->morta = 0;
        else if (a->cursor) tira(a, 1);
        a->falada = false;
        break;
    case T_ALT: {
        const int x = a->cursor ? gira((uint8_t)a->texto[a->cursor - 1]) : 0;
        if (x) a->texto[a->cursor - 1] = (char)x;
        a->falada = false;
        break;
    }
    default:
        if (e.tecla < 0x100) digita(a, (uint8_t)e.tecla);
    }
    return A_NADA;
}
void app_utf8(const app *a, char *o, int max) {
    for (const char *p = a->texto; *p && max > 2; p++) {
        const uint8_t c = (uint8_t)*p;
        if (c < 0x80) *o++ = (char)c, max--;
        else *o++ = (char)(0xC0 | c >> 6), *o++ = (char)(0x80 | (c & 63)), max -= 2;
    }
    *o = 0;
}
