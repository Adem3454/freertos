/* test_telemetry.c - telemetry.c icin kucuk birim testi: make test */
#include <stdio.h>
#include <string.h>
#include "telemetry.h"

static int hata = 0;
#define KONTROL(kosul) do { if (!(kosul)) { printf("BASARISIZ: %s (satir %d)\n", #kosul, __LINE__); hata++; } } while (0)

int main(void)
{
    char buf[TELEMETRY_PAKET_MAX];
    telemetri_paket_t p;

    /* elle hesaplanmis checksum: "SAERO,1200,350.4,2.1,2" karakterlerinin XOR'u = 0x7A */
    const char *icerik = "SAERO,1200,350.4,2.1,2";
    KONTROL(telemetry_checksum(icerik, strlen(icerik)) == 0x7A);

    /* olustur -> ayristir turu */
    int n = paket_olustur(buf, sizeof(buf), 1200, 350.4f, 2.1f, 2);
    KONTROL(n > 0);
    KONTROL(strncmp(buf, "$SAERO,1200,350.4,2.10,2*", 25) == 0);
    KONTROL(paket_ayristir(buf, &p) == TELEMETRY_OK);
    KONTROL(p.zaman_ms == 1200 && p.durum == 2);

    /* satir sonu karakterleri sorun olmamali */
    char satir[TELEMETRY_PAKET_MAX + 4];
    snprintf(satir, sizeof(satir), "%s\r\n", buf);
    KONTROL(paket_ayristir(satir, &p) == TELEMETRY_OK);

    /* bozulmus paketler */
    strcpy(satir, buf); satir[8] = (satir[8] == '9') ? '8' : '9';     /* alan bozuldu */
    KONTROL(paket_ayristir(satir, &p) == TELEMETRY_HATA_CHECKSUM);
    strcpy(satir, buf); satir[strlen(satir) - 1] ^= 0x01;              /* cs bozuldu */
    KONTROL(paket_ayristir(satir, &p) != TELEMETRY_OK);
    strcpy(satir, buf); satir[strlen(satir) - 3] = '\0';               /* '*CS' kesildi */
    KONTROL(paket_ayristir(satir, &p) == TELEMETRY_HATA_BICIM);
    KONTROL(paket_ayristir("merhaba", &p) == TELEMETRY_HATA_BICIM);
    KONTROL(paket_ayristir("", &p) == TELEMETRY_HATA_BICIM);

    printf(hata ? "%d test basarisiz\n" : "Tum testler gecti\n", hata);
    return hata ? 1 : 0;
}
