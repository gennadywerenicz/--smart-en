#ifndef ISO_EVAL_H
#define ISO_EVAL_H
#include <stdint.h>
#include <stdbool.h>

/* Pure insulation-evaluation logic by the potential method. No hardware:
 * this file can be tested on a computer. */

typedef enum {
    ISO_EXCELLENT = 0,  /* excellent, like new */
    ISO_GOOD,           /* good */
    ISO_MARGINAL,       /* satisfactory, but on the edge */
    ISO_NO_MEASURE,     /* not measuring: no bus voltage or a dead channel */
    ISO_BREAKDOWN       /* breakdown */
} iso_state_t;

typedef struct {
    iso_state_t state;
    int32_t  u_plus_mv;     /* bus plus to chassis, mV (+ sign) */
    int32_t  u_minus_mv;    /* bus minus to chassis, mV (- sign) */
    int32_t  bus_mv;        /* U+ - U- */
    int32_t  shift_permille;/* D*1000 signed: + means leakage on the plus side */
    uint32_t r_iso_kohm;    /* insulation resistance estimate, kohm; 0 = not estimated */
    bool     channel_fault; /* channel open circuit / saturation */
} iso_result_t;

/* prev_state is needed for hysteresis. adc_ok=false on an ADC self-test failure. */
iso_result_t iso_evaluate(int32_t u_plus_mv, int32_t u_minus_mv,
                          bool adc_ok, iso_state_t prev_state);
const char *iso_state_name(iso_state_t s); /* short name for the protocol */
#endif
