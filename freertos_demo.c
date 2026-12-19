/*
 * SaeroTech_FC - Paket 3 (Ders 6)
 * FreeRTOS mantiginin (task + delay + queue + priority) tek dosyada
 * deterministik bir "tick" donguysuyle benzetimi (Secenek B - bkz README.md).
 *
 * Derleme: gcc freertos_demo.c -o freertos_demo
 */

#include <stdio.h>
#include <stdint.h>

/* ---------------- Ucus durum makinesi (Paket 2'nin ozeti) ---------------- */
typedef enum { RAMPA, YUKSELME, APOGEE, INIS, INDI } durum_t;

static const char *durum_adi(durum_t d)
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

/* ---------------- "Sensor/FSM task'i" (10 Hz, yuksek oncelik) ----------------
 *
 * Gercek FreeRTOS'ta bu fonksiyon bagimsiz bir task icinde
 * "for(;;) { ...; vTaskDelay(pdMS_TO_TICKS(100)); }" seklinde donerdi.
 * Burada ana dongu (asagida) her 100 ms'de bir cagirarak ayni periyodu
 * sagliyor.
 */
static durum_t fsm_durum = RAMPA;

static void sensor_fsm_task_adim(uint32_t t_ms, float *irtifa_out, float *ivme_out)
{
    /* Sahte (simule) ucus profili: yerde bekleme -> kalkis -> tirmanis -> inis. */
    float irtifa, ivme;
    if (t_ms < 1000) {
        irtifa = 0.0f;
        ivme = 1.0f;
    } else if (t_ms < 2000) {
        ivme = 4.0f; /* kalkis ivmesi, 3g esigini asar */
        irtifa = (t_ms - 1000) * 0.6f;
    } else if (t_ms < 4000) {
        ivme = 1.0f;
        irtifa = 600.0f + (t_ms - 2000) * 0.12f;
    } else if (t_ms < 6000) {
        ivme = 1.0f;
        irtifa = 840.0f - (t_ms - 4000) * 0.35f;
    } else {
        ivme = 0.0f;
        irtifa = 140.0f > 0.0f ? 5.0f : 5.0f;
    }

    /* Basitlestirilmis durum gecisleri (Paket 2'deki tam FSM'in ozeti) */
    if (fsm_durum == RAMPA && ivme > 3.0f) {
        fsm_durum = YUKSELME;
    } else if (fsm_durum == YUKSELME && t_ms >= 4000) {
        fsm_durum = APOGEE;
    } else if (fsm_durum == APOGEE) {
        fsm_durum = INIS;
    } else if (fsm_durum == INIS && t_ms >= 6000) {
        fsm_durum = INDI;
    }

    *irtifa_out = irtifa;
    *ivme_out = ivme;
}

int main(void)
{
    printf("=== Sensor/FSM task iskeleti calisiyor (telemetri task'i henuz yok) ===\n");
    for (uint32_t t_ms = 0; t_ms <= 7000; t_ms += 100) {
        float irtifa, ivme;
        sensor_fsm_task_adim(t_ms, &irtifa, &ivme);
        printf("t=%5ums  irtifa=%7.2f m  ivme=%4.2f g  durum=%s\n",
               t_ms, irtifa, ivme, durum_adi(fsm_durum));
    }
    return 0;
}
