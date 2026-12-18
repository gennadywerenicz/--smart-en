#ifndef PHASE_H
#define PHASE_H
#include <stdbool.h>
/* Bench option: 3 phase currents + 3 phase voltages.
 * Voltages ONLY via isolated sensors of the LEM LV 25-P type.
 * Synchronous sampling: ADC1+ADC2 dual simultaneous, timer-triggered,
 * otherwise the angles between phases drift from sampling skew.
 * We compute Clarke vectors of current and voltage, amplitudes,
 * vector angles and the shift phi = angle(U)-angle(I). */
typedef struct{
    float ia,ib,ic,ua,ub,uc;
    float i_amp,u_amp,i_angle_deg,u_angle_deg,phi_deg;
    bool ok;
} phase_t;
void Phase_Init(void);
void Phase_Process(void);
const phase_t* Phase_Get(void);
void Phase_LogLine(void);
#endif
