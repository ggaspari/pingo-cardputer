// Cardputer (matriz com 74HC138, NS4168) e Cardputer ADV (TCA8418, ES8311). O M5Unified descobre qual é, liga a tela
// e o alto-falante; o teclado é lido aqui. Pinos e ordem das teclas: biblioteca M5Cardputer 1.2.1 (M5Stack, MIT).
#include <M5Unified.h>
#include <driver/gpio.h>
#include <esp_rom_sys.h>
#include "hal.h"

// ---- teclado ----
static bool adv;
static const gpio_num_t SAI[3] = {GPIO_NUM_8, GPIO_NUM_9, GPIO_NUM_11};
static const gpio_num_t ENTRA[7] = {GPIO_NUM_13, GPIO_NUM_15, GPIO_NUM_3, GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_7};
static uint64_t bit(int linha, int coluna) { return 1ull << (linha * 14 + coluna); }

static void matriz_init() {
    for (auto p : SAI) {
        gpio_reset_pin(p);
        gpio_set_direction(p, GPIO_MODE_OUTPUT);
        gpio_set_level(p, 0);
    }
    for (auto p : ENTRA) {
        gpio_reset_pin(p);
        gpio_set_direction(p, GPIO_MODE_INPUT);
        gpio_set_pull_mode(p, GPIO_PULLUP_ONLY);
    }
}
static uint64_t matriz_le() {
    uint64_t m = 0;
    for (int i = 0; i < 8; i++) {
        for (int b = 0; b < 3; b++) gpio_set_level(SAI[b], i >> b & 1);
        esp_rom_delay_us(5);
        for (int j = 0; j < 7; j++)
            if (!gpio_get_level(ENTRA[j])) m |= bit(3 - (i & 3), 2 * j + (i > 3 ? 0 : 1));
    }
    return m;
}

static constexpr uint8_t TCA = 0x34;
static constexpr uint32_t I2C_HZ = 400000;
static uint8_t tca_le(uint8_t r) { return M5.In_I2C.readRegister8(TCA, r, I2C_HZ); }
static void tca_poe(uint8_t r, uint8_t v) { M5.In_I2C.writeRegister8(TCA, r, v, I2C_HZ); }
static void tca_init() {
    tca_poe(0x1D, 0x7F); // 7 linhas
    tca_poe(0x1E, 0xFF); // 8 colunas
    tca_poe(0x1F, 0x00);
    for (int i = 0; i < 16 && tca_le(0x04); i++) {}
    tca_poe(0x02, 0x1F); // limpa os avisos
    tca_poe(0x01, 0x01); // guarda os eventos das teclas
}
static uint64_t tca_teclas() {
    static uint64_t m = 0;
    if (tca_le(0x02) & 0x08) { // a fila de 10 eventos estourou: pode ter perdido uma soltura
        m = 0;
        for (int i = 0; i < 16 && tca_le(0x04); i++) {}
        tca_poe(0x02, 0x1F);
        return m;
    }
    int n = tca_le(0x03) & 0x0F;
    if (n > 10) return m; // falha de leitura do I2C
    for (bool leu = n > 0; n > 0 || leu; n--) {
        if (n == 0) {
            tca_poe(0x02, 0x01);
            break;
        }
        const uint8_t e = tca_le(0x04);
        const int k = (e & 0x7F) - 1, l = k / 10, c = k % 10;
        if (k < 0 || l > 6 || c > 7) continue;
        const uint64_t b = bit(c & 3, 2 * l + (c > 3 ? 1 : 0));
        if (e & 0x80) m |= b;
        else m &= ~b;
    }
    return m;
}

// ---- som: três blocos em rodízio; o M5Unified toca um e guarda o próximo ----
static constexpr int BLOCO = 2400, PRIMEIRO = 960; // 100 ms; o primeiro é menor, para o som começar logo
static int16_t blocos[3][BLOCO];
static int qual, cheio, meta = PRIMEIRO, falhas;
static bool andando;
static void solta() {
    if (!cheio) return;
    if (andando && !M5.Speaker.isPlaying(0)) falhas++;
    M5.Speaker.playRaw(blocos[qual], cheio, 24000, false, 1, 0, false); // espera se já houver dois
    andando = true;
    qual = (qual + 1) % 3;
    cheio = 0;
    meta = BLOCO;
}

extern "C" {
const char *hal_init(void) {
    auto cfg = M5.config();
    cfg.internal_imu = false;
    cfg.internal_mic = false;
    cfg.fallback_board = m5::board_t::board_M5Cardputer;
    M5.begin(cfg);
    adv = M5.getBoard() == m5::board_t::board_M5CardputerADV;
    if (adv) tca_init();
    else matriz_init();
    auto s = M5.Speaker.config();
    s.task_priority = 8;
    s.task_pinned_core = 0;
    M5.Speaker.config(s);
    M5.Speaker.begin();
    M5.Display.setRotation(0); // no M5GFX 0.3 o 0 já é o Cardputer deitado, 240x135
    M5.Display.setBrightness(110);
    return adv ? "cardputer-adv" : M5.getBoard() == m5::board_t::board_M5Cardputer ? "cardputer" : "desconhecida";
}
uint64_t hal_teclas(void) { return adv ? tca_teclas() : matriz_le(); }
bool hal_botao(void) {
    M5.update();
    return M5.BtnA.isPressed();
}
int hal_bateria(void) { return M5.Power.getBatteryLevel(); }
void hal_desenha(int y, int h, const uint16_t *px) {
    M5.Display.pushImage(0, y, 240, h, reinterpret_cast<const lgfx::swap565_t *>(px));
}
void hal_volume(int v) { M5.Speaker.setVolume(v * 255 / 10); }
void hal_som(const int16_t *pcm, int n) {
    for (int i = 0; i < n; i++) {
        blocos[qual][cheio++] = pcm[i];
        if (cheio == meta) solta();
    }
}
void hal_som_fim(void) {
    solta();
    andando = false;
    meta = PRIMEIRO;
}
void hal_som_para(void) {
    M5.Speaker.stop(0);
    cheio = 0;
    andando = false;
    meta = PRIMEIRO;
}
bool hal_som_tocando(void) { return M5.Speaker.isPlaying(0); }
int hal_som_falhas(void) {
    const int f = falhas;
    falhas = 0;
    return f;
}
}
