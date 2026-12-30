#include "teclas.h"
#define ESPERA 400 /* ms até começar a repetir */
#define PASSO 45
static const uint16_t MAPA[56][2] = {
    {'`', '~'}, {'1', '!'}, {'2', '@'}, {'3', '#'}, {'4', '$'}, {'5', '%'}, {'6', '^'}, {'7', '&'}, {'8', '*'},
    {'9', '('}, {'0', ')'}, {'-', '_'}, {'=', '+'}, {T_APAGA, T_APAGA},
    {T_TAB, T_TAB}, {'q', 'Q'}, {'w', 'W'}, {'e', 'E'}, {'r', 'R'}, {'t', 'T'}, {'y', 'Y'}, {'u', 'U'}, {'i', 'I'},
    {'o', 'O'}, {'p', 'P'}, {'[', '{'}, {']', '}'}, {'\\', '|'},
    {T_FN, T_FN}, {T_SHIFT, T_SHIFT}, {'a', 'A'}, {'s', 'S'}, {'d', 'D'}, {'f', 'F'}, {'g', 'G'}, {'h', 'H'},
    {'j', 'J'}, {'k', 'K'}, {'l', 'L'}, {';', ':'}, {'\'', '"'}, {T_ENTER, T_ENTER},
    {T_CTRL, T_CTRL}, {T_OPT, T_OPT}, {T_ALT, T_ALT}, {'z', 'Z'}, {'x', 'X'}, {'c', 'C'}, {'v', 'V'}, {'b', 'B'},
    {'n', 'N'}, {'m', 'M'}, {',', '<'}, {'.', '>'}, {'/', '?'}, {' ', ' '}};
void teclas_init(teclas *t) {
    t->cru = t->firme = 0;
    t->repete = 0;
    t->ultima = -1;
}
static int modificador(uint16_t k) { return k == T_FN || k == T_SHIFT || k == T_CTRL || k == T_OPT; }
static uint8_t mods(uint64_t m) {
    return (m & TECLA(2, 0) ? M_FN : 0) | (m & TECLA(2, 1) ? M_SHIFT : 0) | (m & TECLA(3, 0) ? M_CTRL : 0);
}
static evento faz(int i, uint8_t mod) {
    evento e = {MAPA[i][mod & M_SHIFT ? 1 : 0], mod};
    return e;
}
int teclas_le(teclas *t, uint64_t mapa, uint32_t ms, evento *e, int max) {
    int n = 0;
    /* vale o que apareceu igual em duas leituras seguidas */
    const uint64_t igual = ~(mapa ^ t->cru), novo = (mapa & igual) | (t->firme & ~igual);
    const uint64_t desceu = novo & ~t->firme;
    t->cru = mapa;
    t->firme = novo;
    const uint8_t mod = mods(novo);
    if (t->ultima >= 0 && !(novo >> t->ultima & 1)) t->ultima = -1;
    for (int i = 0; i < 56 && n < max; i++)
        if (desceu >> i & 1 && !modificador(MAPA[i][0])) {
            e[n++] = faz(i, mod);
            const uint16_t k = MAPA[i][0];
            t->ultima = k == T_ENTER || k == T_TAB || k == T_ALT ? -1 : i;
            t->repete = ms + ESPERA;
        }
    if (!n && max && t->ultima >= 0 && (int32_t)(ms - t->repete) >= 0) {
        e[n++] = faz(t->ultima, mod);
        t->repete = ms + PASSO;
    }
    return n;
}
