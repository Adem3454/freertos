/*
 * main.c - SaeroTech_FC Paket 4 (Ders 7-8), Gun 1: C tarafi
 *
 * Sahte ucus verisi -> basinctan irtifa (Paket 1) -> hareketli ortalama (Paket 1)
 * -> ucus FSM'i (Paket 2) -> telemetri paketi -> USART2 / terminal.
 *
 * PC'de (SIL):   make && ./saero_fc > telemetri.txt
 *   Paketler stdout'a, bilgi mesajlari stderr'e yazilir; boylece telemetri.txt
 *   icinde sadece paket satirlari olur.
 * STM32'de:      -DUSE_HAL ile derlenir, paketler huart2 uzerinden gider.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "sensor_proc.h"
#include "flight_fsm.h"
#include "telemetry.h"
#include "sim_flight.h"

#define OLCUM_PERIYODU_MS 100   /* 10 Hz */

#ifdef USE_HAL
#include "main.h"            /* CubeMX'in urettigi baslik: huart2, pin label'lari */
#include "usart.h"
static void paket_gonder(const char *paket)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)paket, (uint16_t)strlen(paket), 100);
    HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 100);
}
static void pyro_atesle(void)
{
    HAL_GPIO_WritePin(PYRO_D5_GPIO_Port, PYRO_D5_Pin, GPIO_PIN_SET);
}
#else
static void paket_gonder(const char *paket)
{
    puts(paket);   /* puts satir sonunu kendisi ekler */
}
static void pyro_atesle(void)
{
    fprintf(stderr, "PYRO TETIKLENDI (D5)\n");
}
#endif

int main(void)
{
    filtre_t filtre;
    fsm_t fsm;
    char paket[TELEMETRY_PAKET_MAX];
    int gonderilen = 0, dogrulanan = 0;

    filtre_init(&filtre);
    fsm_init(&fsm);

    for (int i = 0; i < SIM_ORNEK_SAYISI; i++) {
        uint32_t zaman_ms = (uint32_t)i * OLCUM_PERIYODU_MS;

        /* 1) sensor okumasi (sim) */
        float basinc, ivme;
        sim_ornek_al(i, &basinc, &ivme);

        /* 2) isleme: irtifa ve filtre */
        float irtifa_ham = hesapla_irtifa(basinc);
        float irtifa = filtre_ekle(&filtre, irtifa_ham);

        /* 3) FSM */
        durum_t onceki = fsm.durum;
        durum_t durum = fsm_adim(&fsm, irtifa, ivme);
        if (durum != onceki) {
            fprintf(stderr, "t=%5lu ms  %-8s -> %-8s (irtifa=%.1f m)\n",
                    (unsigned long)zaman_ms, fsm_durum_adi(onceki),
                    fsm_durum_adi(durum), (double)irtifa);
        }
        if (fsm.pyro_yeni) {
            pyro_atesle();
        }

        /* 4) paketle ve gonder */
        int n = paket_olustur(paket, sizeof(paket), zaman_ms, irtifa, ivme, (uint8_t)durum);
        if (n < 0) {
            fprintf(stderr, "HATA: paket olusturulamadi (i=%d)\n", i);
            continue;
        }
        paket_gonder(paket);
        gonderilen++;

        /* 5) kendi kendine dogrulama: gonderdigimiz paket alici tarafinda gecer mi? */
        if (paket_ayristir(paket, NULL) == TELEMETRY_OK) {
            dogrulanan++;
        }
    }

    fprintf(stderr, "Toplam %d paket gonderildi, %d tanesi checksum dogrulamasindan gecti.\n",
            gonderilen, dogrulanan);
    return (gonderilen == dogrulanan) ? 0 : 1;
}
