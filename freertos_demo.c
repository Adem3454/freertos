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

/* ---------------- "Kuyruk" (FreeRTOS'taki xQueue'nun benzetimi) ----------------
 *
 * Gercek FreeRTOS'ta bu, derinligi 1 olan ve xQueueOverwrite() ile
 * her zaman "en guncel degeri" tutan bir queue olurdu (xQueueReceive
 * ile okunur). Burada ayni semantigi basit bir struct + "gecerli"
 * bayragiyla modelliyoruz: sensor/FSM task'i yazar, telemetri task'i
 * en son yazilani okur.
 */
typedef struct {
    uint32_t zaman_ms;
    float irtifa_m;
    float ivme_g;
    durum_t durum;
    int gecerli;
} telemetri_veri_t;

static telemetri_veri_t kuyruk = {0};

static void kuyruga_yaz(uint32_t t_ms, float irtifa, float ivme, durum_t durum)
{
    kuyruk.zaman_ms = t_ms;
    kuyruk.irtifa_m = irtifa;
    kuyruk.ivme_g = ivme;
    kuyruk.durum = durum;
    kuyruk.gecerli = 1;
}

static int kuyruktan_oku(telemetri_veri_t *out)
{
    if (!kuyruk.gecerli) {
        return 0;
    }
    *out = kuyruk;
    return 1;
}

/* ---------------- "Sensor/FSM task'i" (10 Hz, yuksek oncelik) ----------------
 *
 * Gercek FreeRTOS'ta bu fonksiyon bagimsiz bir task icinde
 * "for(;;) { ...; vTaskDelay(pdMS_TO_TICKS(100)); }" seklinde donerdi.
 * Burada ana dongu (asagida) her 100 ms'de bir cagirarak ayni periyodu
 * sagliyor.
 */
static durum_t fsm_durum = RAMPA;

static void sensor_fsm_task_adim(uint32_t t_ms)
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
        irtifa = 5.0f;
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

    /* Task'in isi burada biter: sonucu kuyruga yazar, kendi hallerini
       tutar, baska bir task'i beklemez. */
    kuyruga_yaz(t_ms, irtifa, ivme, fsm_durum);
}

/* ---------------- "Telemetri task'i" (1 Hz, dusuk oncelik) ----------------
 *
 * Gercek FreeRTOS'ta: "for(;;) { xQueueReceive(...); printf(...);
 * vTaskDelay(pdMS_TO_TICKS(1000)); }". Burada ana dongu her 1000 ms'de
 * bir cagiriyor.
 */
static void telemetri_task_adim(void)
{
    telemetri_veri_t v;
    if (kuyruktan_oku(&v)) {
        printf("Telemetri: irtifa=%.2f m, ivme=%.2f g, durum=%s\n",
               v.irtifa_m, v.ivme_g, durum_adi(v.durum));
    } else {
        printf("Telemetri: henuz veri yok\n");
    }
}

/* ---------------- Ana dongu: basit "scheduler" ----------------
 *
 * Her 100 ms'lik tick'te: once sensor/FSM task'inin (yuksek oncelik)
 * calisma zamani gelip gelmedigine bakilir ve gelmisse CALISTIRILIR;
 * ANCAK SONRA telemetri task'i (dusuk oncelik) kontrol edilir. t=1000,
 * 2000, ... ms gibi iki periyodun CAKISTIGI anlarda bile sensor/FSM
 * her zaman once isler -- yani dusuk oncelikli task, yuksek oncelikliyi
 * hicbir zaman geciktirmez. Gercek FreeRTOS'ta bu sira, sensor/FSM
 * task'ina (uxPriority degeri ile) telemetriden daha yuksek oncelik
 * verilerek saglanir: scheduler, ayni an hazir olan iki task'tan
 * oncelikli olani secer.
 */
static void ana_dongu(void)
{
    for (uint32_t t_ms = 0; t_ms <= 7000; t_ms += 100) {

        if (t_ms % 100 == 0) {           /* 10 Hz: yuksek oncelikli task */
            sensor_fsm_task_adim(t_ms);
        }

        if (t_ms % 1000 == 0) {          /* 1 Hz: dusuk oncelikli task  */
            telemetri_task_adim();
        }
    }
}

int main(void)
{
    printf("=== FreeRTOS mantigi benzetimi calisiyor ===\n");
    ana_dongu();
    printf("=== Bitti ===\n");
    return 0;
}
