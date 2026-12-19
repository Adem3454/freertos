/*
 * telemetry.h - Telemetri paketi olusturma ve dogrulama
 *
 * Paket bicimi (metin tabanli, satir sonu ayri eklenir):
 *     $SAERO,<zaman_ms>,<irtifa_m>,<ivme_g>,<durum>*<CS>
 *   - '$'  : paket baslangici
 *   - alanlar virgulle ayrilir, durum 0..4 (RAMPA..INDI)
 *   - CS   : '$' ile '*' ARASINDAKI tum karakterlerin XOR'u, 2 haneli buyuk HEX
 */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stddef.h>

#define TELEMETRY_PAKET_MAX 96   /* tek paket icin tampon boyutu (bayt) */

#define TELEMETRY_OK              0
#define TELEMETRY_HATA_BICIM     (-1)   /* '$', '*', alan sayisi vb. bozuk */
#define TELEMETRY_HATA_CHECKSUM  (-2)   /* checksum tutmuyor */

typedef struct {
    uint32_t zaman_ms;
    float    irtifa_m;
    float    ivme_g;
    uint8_t  durum;
} telemetri_paket_t;

/* Verilen baytlarin XOR'unu dondurur. */
uint8_t telemetry_checksum(const char *veri, size_t uzunluk);

/* Paketi buf'a yazar ("$SAERO,...*CS", satir sonu YOK).
   Basarida paket uzunlugunu, tampon yetmezse -1 dondurur. */
int paket_olustur(char *buf, size_t buf_boyut,
                  uint32_t zaman_ms, float irtifa_m, float ivme_g, uint8_t durum);

/* Gelen bir satiri dogrular ve cozer. Sondaki \r \n karakterleri yok sayilir.
   TELEMETRY_OK / TELEMETRY_HATA_BICIM / TELEMETRY_HATA_CHECKSUM dondurur. */
int paket_ayristir(const char *satir, telemetri_paket_t *cikti);

#endif /* TELEMETRY_H */
