/*
 * sim_flight.c - Sahte ucus verisi
 *
 * Paket 2'deki 70 orneklik profil (yerde bekleme, hizli yukselme, i=27'de
 * kasitli gurultu, apogee, inis, yere inis) ortada duruyor. Basina 30 ornek
 * (rampada bekleme), sonuna 50 ornek (yerde bekleme) eklenerek toplam 150
 * paket elde edildi. Bu veri basinca cevrilip main'e "sensor olcumu" gibi verilir.
 */
#include "sim_flight.h"
#include "sensor_proc.h"
#include <stdint.h>

#define ONCE_RAMPA  30
#define PAKET2_N    70

static const float paket2_irtifa[PAKET2_N] = {
    /* RAMPA */
      0.1f,  -0.1f,  0.2f,  -0.2f, 0.1f, 0.0f, -0.1f, 0.2f, 0.0f, -0.1f,
    /* YUKSELME - boost */
      5.0f,  20.0f,  45.0f,  80.0f, 125.0f, 180.0f, 245.0f, 310.0f, 375.0f, 440.0f,
    /* coast, i=27 kasitli gurultu (710), coast devam */
    500.0f, 550.0f, 595.0f, 635.0f, 670.0f, 700.0f, 725.0f,
    710.0f,
    745.0f, 765.0f, 782.0f, 796.0f, 808.0f, 818.0f, 826.0f, 832.0f, 836.0f, 838.0f, 839.0f, 840.0f,
    /* apogee sonrasi */
    835.0f, 825.0f, 810.0f, 790.0f, 765.0f,
    /* INIS */
    745.0f, 700.0f, 650.0f, 590.0f, 520.0f, 445.0f, 365.0f, 285.0f, 210.0f, 145.0f,
     95.0f,  60.0f,  35.0f,  18.0f,   8.0f,   3.0f,   2.0f,   2.0f,   1.0f,
    /* INDI */
      1.0f,   1.0f,   1.0f,   1.0f,   1.0f,   1.0f
};

static const float paket2_ivme[PAKET2_N] = {
    1.00f, 0.98f, 1.02f, 0.97f, 1.01f, 1.00f, 0.99f, 1.02f, 1.00f, 0.98f,
    4.00f, 4.00f, 4.00f, 4.00f, 4.00f, 3.50f, 3.00f, 2.00f, 1.50f, 1.20f,
    1.10f, 1.05f, 1.00f, 1.00f, 0.95f, 0.90f, 0.90f,
    0.85f,
    0.90f, 0.95f, 0.95f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f,
    1.00f, 1.00f, 1.00f, 1.00f, 1.00f,
    1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f,
    1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f,
    /* yerde duran roket 1 g olcer (Paket 2'de 0 idi) */
    1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f
};

/* Tekrarlanabilir sahte gurultu: basit dogrusal esdegerli uretec (LCG).
   rand() yerine bunu kullaniyoruz ki her calistirmada ayni dosya cikar. */
static float gurultu(float genlik)
{
    static uint32_t tohum = 12345u;
    tohum = tohum * 1664525u + 1013904223u;
    float u = (float)((tohum >> 8) & 0xFFFFu) / 65535.0f;   /* 0..1 */
    return (u * 2.0f - 1.0f) * genlik;                       /* -genlik..+genlik */
}

void sim_ornek_al(int i, float *basinc_hpa, float *ivme_g)
{
    float irtifa, ivme;

    if (i < ONCE_RAMPA) {
        irtifa = 0.0f;
        ivme = 1.0f;
    } else if (i < ONCE_RAMPA + PAKET2_N) {
        irtifa = paket2_irtifa[i - ONCE_RAMPA];
        ivme = paket2_ivme[i - ONCE_RAMPA];
    } else {
        irtifa = 1.0f;
        ivme = 1.0f;
    }

    /* basinc sensoru gurultusu: +-0.03 hPa (yerde yaklasik +-0.25 m) */
    *basinc_hpa = hesapla_basinc(irtifa) + gurultu(0.03f);
    *ivme_g = ivme + gurultu(0.02f);
}
