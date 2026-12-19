/*
 * sensor_proc.h - Paket 1'den: basinctan irtifaya ve hareketli ortalama filtresi
 */
#ifndef SENSOR_PROC_H
#define SENSOR_PROC_H

#define FILTRE_PENCERE 3   /* son 3 olcumun ortalamasi (Paket 1 ile ayni) */

/* Akan veri icin hareketli ortalama filtresinin durumu (halka tampon) */
typedef struct {
    float tampon[FILTRE_PENCERE];
    int   sayi;   /* tamponda su an kac olcum var (en fazla FILTRE_PENCERE) */
    int   sonraki;/* siradaki olcumun yazilacagi yer */
} filtre_t;

/* Basinctan (hPa) irtifaya (m): standart atmosfer yaklasigi */
float hesapla_irtifa(float basinc_hpa);

/* Irtifadan basinca (hPa): hesapla_irtifa'nin tersi, sadece sim icin kullanilir */
float hesapla_basinc(float irtifa_m);

void  filtre_init(filtre_t *f);
/* Yeni olcumu ekler, o ana kadarki hareketli ortalamayi dondurur.
   Ilk iki olcumde elde kac olcum varsa onlarin ortalamasi alinir. */
float filtre_ekle(filtre_t *f, float yeni);

#endif /* SENSOR_PROC_H */
