/* Pingo no Cardputer: digite, aperte enter e o próprio ESP32-S3 fala. Sem rede e sem PSRAM.
 *   núcleo 1: leitura do texto e vocoder        núcleo 0: decoder (tarefa do motor), teclado, tela e alto-falante */
#include <stdio.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "app.h"
#include "hal.h"
#include "tela.h"
#include "voice.h"
#define INTERNA (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
#define FAIXA 27
typedef struct {
    char texto[2 * APP_TEXTO + 1]; /* UTF-8 */
    uint8_t voz, idioma, vel;
    uint32_t vez;
} pedido;
int8_t pingo_w16[PINGO_W16] __attribute__((aligned(4))); /* pesos do vocoder do idioma em uso (ver components/voice.cmake) */
static const voice_t *const VOZES[] = {&voice_pt, &voice_en};
static app A;
static SemaphoreHandle_t trava;
static QueueHandle_t pedidos;           /* cabe um: o mais novo vale */
static volatile uint32_t vez;           /* muda a cada enter ou parada: quem está falando percebe e larga */
static void *mem;
static int64_t agora(void) { return esp_timer_get_time(); }
/* só mexe na tela se ninguém pediu outra coisa nesse meio-tempo */
static void mostra(const pedido *p, int estado, float feito) {
    xSemaphoreTake(trava, portMAX_DELAY);
    if (vez == p->vez) {
        A.estado = (uint8_t)estado;
        A.feito = feito;
    }
    xSemaphoreGive(trava);
}
static void fala(const pedido *p) {
    static int em_uso = -1;
    static int16_t pcm[240];
    const voice_t *v = VOZES[p->idioma];
    if (em_uso != p->idioma) {
        if (em_uso >= 0) v->forget();
        em_uso = p->idioma;
    }
    hal_som_falhas();
    const int64_t t0 = agora();
    int64_t primeiro = 0, espera = 0;
    int n = 0, total = 0;
    if (v->start(mem, p->texto, p->voz, p->vel / 10.f)) {
        mostra(p, E_ERRO, 0);
        return;
    }
    while (vez == p->vez && (n = v->next(mem, pcm, 240)) > 0) {
        if (!primeiro) primeiro = agora() - t0;
        total += n;
        const int64_t e = agora();
        hal_som(pcm, n);
        espera += agora() - e;
        if (total % 2400 == 240) mostra(p, E_FALANDO, v->done(mem));
    }
    if (vez != p->vez) {
        hal_som_para();
        v->start(mem, "", 0, 1.f); /* solta a tarefa do decoder */
        return;
    }
    if (n < 0) {
        hal_som_para();
        mostra(p, E_ERRO, 0);
        return;
    }
    const float seg = total / 24000.f, xrt = seg / ((agora() - t0 - espera) * 1e-6f + 1e-6f);
    hal_som_fim();
    mostra(p, E_FALANDO, 1);
    while (vez == p->vez && hal_som_tocando()) vTaskDelay(pdMS_TO_TICKS(10));
    if (vez != p->vez) hal_som_para();
    mostra(p, E_PRONTO, 0);
    printf("FALA amostras=%d audio=%.2fs velocidade=%.2fx primeiro=%dms falhas=%d ram=%u pilha=%u\n", total, (double)seg,
           (double)xrt, (int)(primeiro / 1000), hal_som_falhas(), (unsigned)heap_caps_get_free_size(INTERNA),
           (unsigned)uxTaskGetStackHighWaterMark(NULL));
}
static void tarefa_voz(void *u) {
    (void)u;
    static pedido p;
    for (;;)
        if (xQueueReceive(pedidos, &p, portMAX_DELAY) == pdTRUE && p.vez == vez) fala(&p);
}
/* ---- ajustes guardados ---- */
static void ajustes_le(void) {
    nvs_handle_t h;
    uint32_t v;
    if (nvs_open("pingo", NVS_READONLY, &h)) return;
    if (!nvs_get_u32(h, "ajustes", &v)) {
        const uint8_t vel = v >> 8 & 255, vol = v >> 16 & 255;
        A.voz = v & 1;
        A.idioma = v >> 1 & 1;
        if (vel >= 5 && vel <= 20) A.vel = vel;
        if (vol <= 10) A.vol = vol;
    }
    nvs_close(h);
}
static void ajustes_grava(void) {
    nvs_handle_t h;
    if (nvs_open("pingo", NVS_READWRITE, &h)) return;
    nvs_set_u32(h, "ajustes", A.voz | A.idioma << 1 | A.vel << 8 | A.vol << 16);
    nvs_commit(h);
    nvs_close(h);
}
/* ---- tela: só vão para o painel as faixas que mudaram ---- */
static void tarefa_tela(void *u) {
    (void)u;
    static app s;
    static uint32_t visto[TELA_H / FAIXA];
    uint16_t *px = heap_caps_malloc(TELA_W * FAIXA * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    for (; px; vTaskDelay(pdMS_TO_TICKS(40))) {
        xSemaphoreTake(trava, portMAX_DELAY);
        s = A;
        xSemaphoreGive(trava);
        const bool pisca = agora() / 500000 % 2 == 0;
        for (int i = 0; i < TELA_H / FAIXA; i++) {
            tela_faixa(&s, pisca, i * FAIXA, FAIXA, px);
            uint32_t c = 2166136261u;
            for (int k = 0; k < TELA_W * FAIXA; k++) c = (c ^ px[k]) * 16777619u;
            if (c == visto[i]) continue;
            visto[i] = c;
            hal_desenha(i * FAIXA, FAIXA, px);
        }
    }
    vTaskDelete(NULL);
}
/* ---- teclado ---- */
static void manda(void) { /* com a trava */
    static pedido p;
    app_utf8(&A, p.texto, sizeof p.texto);
    p.voz = A.voz;
    p.idioma = A.idioma;
    p.vel = A.vel;
    p.vez = ++vez;
    A.estado = E_LENDO;
    A.feito = 0;
    xQueueOverwrite(pedidos, &p);
}
void app_main(void) {
    /* se falhar, só não guarda os ajustes. Não apagar: com o M5Launcher, esta área também é dele */
    nvs_flash_init();
    /* 94 KB de uma vez: antes que a tela e o som repartam a memória */
    const int tam = voice_pt.size > voice_en.size ? voice_pt.size : voice_en.size;
    mem = heap_caps_calloc(1, tam, INTERNA);
    app_init(&A);
    ajustes_le();
    const char *placa = hal_init();
    hal_volume(A.vol);
    trava = xSemaphoreCreateMutex();
    pedidos = xQueueCreate(1, sizeof(pedido));
    printf("PINGO placa=%s memoria=%d ram=%u maior=%u\n", placa, tam, (unsigned)heap_caps_get_free_size(INTERNA),
           (unsigned)heap_caps_get_largest_free_block(INTERNA));
    configASSERT(mem && trava && pedidos);
    xTaskCreatePinnedToCore(tarefa_voz, "voz", 16384, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(tarefa_tela, "tela", 6144, NULL, 2, NULL, 0);
    teclas t;
    teclas_init(&t);
    vTaskPrioritySet(NULL, 6); /* o teclado passa na frente do decoder */
    bool botao = false, grava = false;
    int64_t mexeu = 0, bat = 0;
    for (;; vTaskDelay(pdMS_TO_TICKS(10))) {
        evento e[6];
        const int64_t ja = agora();
        int n = teclas_le(&t, hal_teclas(), (uint32_t)(ja / 1000), e, 5);
        const bool b = hal_botao();
        if (b && !botao) e[n++] = (evento){T_ENTER, 0}; /* G0 repete a frase */
        botao = b;
        for (int i = 0; i < n; i++) {
            xSemaphoreTake(trava, portMAX_DELAY);
            const int r = app_tecla(&A, e[i]);
            if (r == A_FALA) manda();
            if (r == A_PARA) {
                vez++;
                A.estado = E_PRONTO;
            }
            xSemaphoreGive(trava);
            if (r == A_AJUSTE) {
                hal_volume(A.vol);
                grava = true;
                mexeu = ja;
            }
        }
        /* gravar na flash para os dois núcleos por um instante: só com a voz calada */
        if (grava && ja - mexeu > 2000000 && A.estado == E_PRONTO) {
            ajustes_grava();
            grava = false;
        }
        if (!bat || ja - bat > 15000000) {
            A.bateria = hal_bateria();
            bat = ja;
        }
    }
}
