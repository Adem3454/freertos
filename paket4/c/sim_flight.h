/*
 * sim_flight.h - Sahte ucus verisi (SIL): gercek barometre/IMU yerine gecer
 */
#ifndef SIM_FLIGHT_H
#define SIM_FLIGHT_H

#define SIM_ORNEK_SAYISI 150   /* 150 ornek x 100 ms = 15 s'lik ucus */

/* i. ornek icin basinc (hPa) ve ivme (g) dondurur. Basinc, irtifa profilinden
   barometrik formulun tersiyle uretilir ve kucuk bir gurultu eklenir. */
void sim_ornek_al(int i, float *basinc_hpa, float *ivme_g);

#endif
