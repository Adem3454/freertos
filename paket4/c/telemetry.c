/*
 * telemetry.c - Telemetri paketi olusturma ve dogrulama
 */
#include "telemetry.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

uint8_t telemetry_checksum(const char *veri, size_t uzunluk)
{
    uint8_t cs = 0;
    for (size_t i = 0; i < uzunluk; i++) {
        cs ^= (uint8_t)veri[i];
    }
    return cs;
}

int paket_olustur(char *buf, size_t buf_boyut,
                  uint32_t zaman_ms, float irtifa_m, float ivme_g, uint8_t durum)
{
    char icerik[TELEMETRY_PAKET_MAX];

    /* "-0.0" gibi gorunen eksi sifirlari engelle (gurultu yuzunden olusabilir) */
    if (irtifa_m > -0.05f && irtifa_m < 0.05f) {
        irtifa_m = 0.0f;
    }

    /* '$' ile '*' arasindaki kisim: checksum sadece bunun uzerinden hesaplanir */
    int n = snprintf(icerik, sizeof(icerik), "SAERO,%lu,%.1f,%.2f,%u",
                     (unsigned long)zaman_ms, (double)irtifa_m, (double)ivme_g,
                     (unsigned)durum);
    if (n < 0 || (size_t)n >= sizeof(icerik)) {
        return -1;
    }

    uint8_t cs = telemetry_checksum(icerik, (size_t)n);
    int m = snprintf(buf, buf_boyut, "$%s*%02X", icerik, (unsigned)cs);
    if (m < 0 || (size_t)m >= buf_boyut) {
        return -1;
    }
    return m;
}

int paket_ayristir(const char *satir, telemetri_paket_t *cikti)
{
    char kopya[TELEMETRY_PAKET_MAX];
    size_t uzun = strlen(satir);

    /* satir sonu karakterlerini at */
    while (uzun > 0 && (satir[uzun - 1] == '\r' || satir[uzun - 1] == '\n')) {
        uzun--;
    }
    if (uzun == 0 || uzun >= sizeof(kopya)) {
        return TELEMETRY_HATA_BICIM;
    }
    memcpy(kopya, satir, uzun);
    kopya[uzun] = '\0';

    if (kopya[0] != '$') {
        return TELEMETRY_HATA_BICIM;
    }
    char *yildiz = strrchr(kopya, '*');
    if (yildiz == NULL || strlen(yildiz) != 3) {   /* '*' + tam 2 hex hane */
        return TELEMETRY_HATA_BICIM;
    }

    char *son = NULL;
    unsigned long gelen_cs = strtoul(yildiz + 1, &son, 16);
    if (*son != '\0') {
        return TELEMETRY_HATA_BICIM;
    }

    const char *icerik = kopya + 1;
    size_t icerik_uzun = (size_t)(yildiz - icerik);
    if ((unsigned long)telemetry_checksum(icerik, icerik_uzun) != gelen_cs) {
        return TELEMETRY_HATA_CHECKSUM;
    }

    /* checksum tuttu: alanlari coz */
    *yildiz = '\0';
    unsigned long t;
    float irtifa, ivme;
    unsigned durum;
    char fazlalik;
    if (sscanf(icerik, "SAERO,%lu,%f,%f,%u%c", &t, &irtifa, &ivme, &durum, &fazlalik) != 4
        || durum > 4) {
        return TELEMETRY_HATA_BICIM;
    }

    if (cikti != NULL) {
        cikti->zaman_ms = (uint32_t)t;
        cikti->irtifa_m = irtifa;
        cikti->ivme_g   = ivme;
        cikti->durum    = (uint8_t)durum;
    }
    return TELEMETRY_OK;
}
