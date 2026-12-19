/*
 * flight_fsm.h - Paket 2'den: ucus durum makinesi (FSM) ve apogee tespiti
 */
#ifndef FLIGHT_FSM_H
#define FLIGHT_FSM_H

/* Sira onemli: telemetri paketinde durum bu sayiyla gider (0..4) */
typedef enum { RAMPA = 0, YUKSELME, APOGEE, INIS, INDI } durum_t;

#define IVME_ESIK_G            3.0f  /* RAMPA -> YUKSELME esigi (g)                  */
#define APOGEE_DUSUS_ESIK_M    3.0f  /* max irtifadan bu kadar asagi = "dusus" ornegi */
#define APOGEE_ARDISIK_ORNEK   5     /* kac ardisik dusus ornegi gerekli              */
#define YUKSELME_TIMEOUT_ORNEK 50    /* 50 ornek x 100 ms = 5 s sonra yedek apogee    */
#define INIS_IRTIFA_ESIK_M     5.0f  /* INIS -> INDI: bu irtifanin altinda ...        */
#define INIS_HAREKETSIZLIK_M   2.0f  /* ... ve ardisik ornekler arasi fark bundan az  */

typedef struct {
    durum_t durum;
    float   max_irtifa;
    float   onceki_irtifa;
    int     dusus_sayaci;
    int     yukselme_ornek_sayaci;
    int     pyro_tetiklendi;  /* kalici bayrak: pyro sadece BIR KEZ tetiklenir */
    int     pyro_yeni;        /* sadece tetiklendigi adimda 1: main bunu okuyup pini surer */
    int     timeout_oldu;     /* apogee'ye timeout ile gecildiyse 1 */
} fsm_t;

void        fsm_init(fsm_t *f);
/* Her yeni olcumde bir kez cagrilir (10 Hz). Guncel durumu dondurur. */
durum_t     fsm_adim(fsm_t *f, float irtifa_m, float ivme_g);
const char *fsm_durum_adi(durum_t d);

#endif /* FLIGHT_FSM_H */
