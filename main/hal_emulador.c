/* Para o QEMU: um roteiro aperta as teclas, o som sai cru pela UART1 e nada vai para a tela. */
#include <stdio.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_timer.h"
#include "hal.h"
#include "teclas.h"
/* \n enter, \t tab, \1 fn+L, \2 espera falar 0,3 s e aperta fn+`; o resto é digitado como está */
static const char ROTEIRO[] = "Ol'a, est'a 25% mais frio.\n"
                              "\tS~ao 14h30 em Curitiba.\n"
                              "\1It is 2:30 p.m. and 25% colder.\n"
                              "\1\tUma frase comprida, que vai ser cortada no meio antes de chegar ao fim dela.\n\2"
                              "Ol'a, est'a 25% mais frio.\n";
static const char *const NORMAL = "`1234567890-=\b\tqwertyuiop[]\\\3\3asdfghjkl;'\n\3\3\3zxcvbnm,./ ",
                  *const ALTO = "~!@#$%^&*()_+\b\tQWERTYUIOP{}|\3\3ASDFGHJKL:\"\n\3\3\3ZXCVBNM<>? ";
static volatile int amostras, falando;
const char *hal_init(void) {
    const uart_config_t c = {.baud_rate = 921600, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
                             .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT};
    uart_driver_install(UART_NUM_1, 256, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_1, &c);
    return "emulador";
}
static uint64_t mapa(char c) {
    if (c == 1) return TECLA(2, 0) | TECLA(2, 10);
    if (c == 2) return TECLA(2, 0) | TECLA(0, 0);
    const char *p = strchr(NORMAL, c);
    if (p) return 1ull << (p - NORMAL);
    p = strchr(ALTO, c);
    return p ? 1ull << (p - ALTO) | TECLA(2, 1) : 0;
}
uint64_t hal_teclas(void) {
    static const char *p = ROTEIRO;
    static int fase;
    static bool fim;
    if (!*p) {
        if (!falando && !fim) fim = true, puts("ROTEIRO FIM");
        return 0;
    }
    if (!fase && falando && (*p != 2 || amostras < 7200)) return 0; /* espera a frase */
    const uint64_t m = fase < 3 ? mapa(*p) : 0;
    if (++fase == 6) {
        if (*p == '\n') falando = 1;
        fase = 0;
        p++;
    }
    return m;
}
bool hal_botao(void) { return false; }
int hal_bateria(void) { return 80; }
void hal_desenha(int y, int h, const uint16_t *px) { (void)y, (void)h, (void)px; }
void hal_volume(int v) { (void)v; }
void hal_som(const int16_t *pcm, int n) {
    uart_write_bytes(UART_NUM_1, pcm, n * 2);
    amostras += n;
}
static void acaba(void) {
    uart_wait_tx_done(UART_NUM_1, portMAX_DELAY);
    amostras = 0;
}
void hal_som_fim(void) { acaba(); }
void hal_som_para(void) {
    printf("PARA amostras=%d\n", amostras);
    acaba();
    falando = 0;
}
bool hal_som_tocando(void) {
    falando = 0;
    return false;
}
int hal_som_falhas(void) { return 0; }
