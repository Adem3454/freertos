/*
 * sensor_proc.c - Paket 1'den: basinctan irtifaya ve hareketli ortalama filtresi
 */
#include "sensor_proc.h"
#include <math.h>

/* const: deniz seviyesi referans basinci hic degismez (ROM'da kalir) */
static const float P0_HPA = 1013.25f;

float hesapla_irtifa(float basinc_hpa)
{
    return 44330.0f * (1.0f - powf(basinc_hpa / P0_HPA, 1.0f / 5.255f));
}

float hesapla_basinc(float irtifa_m)
{
    return P0_HPA * powf(1.0f - irtifa_m / 44330.0f, 5.255f);
}

void filtre_init(filtre_t *f)
{
    for (int i = 0; i < FILTRE_PENCERE; i++) {
        f->tampon[i] = 0.0f;
    }
    f->sayi = 0;
    f->sonraki = 0;
}

float filtre_ekle(filtre_t *f, float yeni)
{
    f->tampon[f->sonraki] = yeni;
    f->sonraki = (f->sonraki + 1) % FILTRE_PENCERE;
    if (f->sayi < FILTRE_PENCERE) {
        f->sayi++;
    }

    float toplam = 0.0f;
    for (int i = 0; i < f->sayi; i++) {
        toplam += f->tampon[i];
    }
    return toplam / (float)f->sayi;
}
