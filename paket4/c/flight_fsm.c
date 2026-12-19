/*
 * flight_fsm.c - Paket 2'den: ucus durum makinesi (FSM) ve apogee tespiti
 *
 * Paket 2'deki mantigin aynisi; tek fark, durum degiskenlerinin global
 * olmayip fsm_t icinde tutulmasi ve printf/log yerine bayrak donmesidir.
 * Boylece ayni kod hem PC'de hem STM32'de calisir.
 */
#include "flight_fsm.h"
#include <math.h>

void fsm_init(fsm_t *f)
{
    f->durum = RAMPA;
    f->max_irtifa = -1e9f;
    f->onceki_irtifa = 0.0f;
    f->dusus_sayaci = 0;
    f->yukselme_ornek_sayaci = 0;
    f->pyro_tetiklendi = 0;
    f->pyro_yeni = 0;
    f->timeout_oldu = 0;
}

durum_t fsm_adim(fsm_t *f, float irtifa, float ivme)
{
    f->pyro_yeni = 0;

    switch (f->durum) {

    case RAMPA:
        /* Arming: yukselme baslamadan apogee kosulu hic kontrol edilmez. */
        if (ivme > IVME_ESIK_G) {
            f->durum = YUKSELME;
            f->max_irtifa = irtifa;
            f->dusus_sayaci = 0;
            f->yukselme_ornek_sayaci = 0;
        }
        break;

    case YUKSELME:
        f->yukselme_ornek_sayaci++;

        if (irtifa > f->max_irtifa) {
            f->max_irtifa = irtifa;
            f->dusus_sayaci = 0;              /* yeni zirve: sayac sifirlanir */
        } else if (irtifa <= f->max_irtifa - APOGEE_DUSUS_ESIK_M) {
            f->dusus_sayaci++;
        }

        if (f->dusus_sayaci >= APOGEE_ARDISIK_ORNEK) {
            f->durum = APOGEE;                /* N ardisik ornekle dogrulandi */
        } else if (f->yukselme_ornek_sayaci >= YUKSELME_TIMEOUT_ORNEK) {
            f->durum = APOGEE;                /* timeout: guvenli yedek */
            f->timeout_oldu = 1;
        }
        break;

    case APOGEE:
        if (!f->pyro_tetiklendi) {
            f->pyro_tetiklendi = 1;           /* sadece bir kez */
            f->pyro_yeni = 1;
        }
        f->durum = INIS;
        break;

    case INIS:
        if (irtifa < INIS_IRTIFA_ESIK_M &&
            fabsf(irtifa - f->onceki_irtifa) < INIS_HAREKETSIZLIK_M) {
            f->durum = INDI;
        }
        break;

    case INDI:
        break; /* son durum */
    }

    f->onceki_irtifa = irtifa;
    return f->durum;
}

const char *fsm_durum_adi(durum_t d)
{
    switch (d) {
    case RAMPA:    return "RAMPA";
    case YUKSELME: return "YUKSELME";
    case APOGEE:   return "APOGEE";
    case INIS:     return "INIS";
    case INDI:     return "INDI";
    default:       return "BILINMEYEN";
    }
}
