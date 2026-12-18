#include "iso_eval.h"
#include "config.h"

/* The mechanism, like insulation monitoring in switchgear in a control room:
 * two high-impedance dividers pull the chassis to the middle between the bus rails.
 * Insulation intact — chassis in the middle, U+ = -U-, shift D = 0.
 * Leakage on one side pulls the chassis towards that rail, |D| grows.
 * We inject nothing: the car provides the voltage, divider current is microamps.
 *
 * The method's blind spot: symmetric leakage on both sides produces no shift.
 * This is stated honestly in the documentation; code cannot cure it. */

static int32_t abs32(int32_t x) { return x < 0 ? -x : x; }

iso_result_t iso_evaluate(int32_t u_plus_mv, int32_t u_minus_mv,
                          bool adc_ok, iso_state_t prev_state)
{
    iso_result_t r = {0};
    r.u_plus_mv = u_plus_mv;
    r.u_minus_mv = u_minus_mv;
    r.bus_mv = u_plus_mv - u_minus_mv;

    /* Fail-safe above all: no trustworthy measurement means an honest
     * "not measuring", not a false "excellent". */
    if (!adc_ok || r.bus_mv < CFG_MIN_BUS_VOLTAGE_V * 1000) {
        r.state = ISO_NO_MEASURE;
        return r;
    }
    if (r.bus_mv > CFG_MAX_BUS_VOLTAGE_V * 1000 ||
        u_plus_mv < 0 || u_minus_mv > 0) {
        /* Signs swapped or the input saturated: open lower leg,
         * divider breakdown, reversed polarity during installation. */
        r.state = ISO_NO_MEASURE;
        r.channel_fault = true;
        return r;
    }

    r.shift_permille = (int32_t)(((int64_t)(u_plus_mv + u_minus_mv) * 1000) / r.bus_mv);
    int32_t d = abs32(r.shift_permille);

    /* Insulation R estimate for one-sided leakage:
     * |D| = Rd / (Rd + 2R)  =>  R = Rd * (1-|D|) / (2|D|), Rd is the divider to the chassis.
     * This is an order-of-magnitude estimate, not a laboratory measurement. */
    if (d > 0 && d < 1000) {
        r.r_iso_kohm = (uint32_t)(((uint64_t)CFG_DIVIDER_TO_CHASSIS_KOHM *
                                   (uint32_t)(1000 - d)) / (uint32_t)(2 * d));
    }

    /* Thresholds with hysteresis: worsening applies right at the threshold,
     * improvement only when the shift has gone below the threshold minus hysteresis.
     * That way the scale does not blink at a boundary, and a fault is not masked. */
    int32_t t_exc = CFG_D_EXCELLENT_PERMILLE;
    int32_t t_good = CFG_D_GOOD_PERMILLE;
    int32_t t_marg = CFG_D_MARGINAL_PERMILLE;
    if (prev_state == ISO_GOOD || prev_state == ISO_MARGINAL || prev_state == ISO_BREAKDOWN)
        t_exc -= CFG_D_HYSTERESIS_PERMILLE;
    if (prev_state == ISO_MARGINAL || prev_state == ISO_BREAKDOWN)
        t_good -= CFG_D_HYSTERESIS_PERMILLE;
    if (prev_state == ISO_BREAKDOWN)
        t_marg -= CFG_D_HYSTERESIS_PERMILLE;

    if (d < t_exc)       r.state = ISO_EXCELLENT;
    else if (d < t_good) r.state = ISO_GOOD;
    else if (d < t_marg) r.state = ISO_MARGINAL;
    else                 r.state = ISO_BREAKDOWN;
    return r;
}

const char *iso_state_name(iso_state_t s)
{
    switch (s) {
    case ISO_EXCELLENT:  return "EXCELLENT";
    case ISO_GOOD:       return "GOOD";
    case ISO_MARGINAL:   return "MARGINAL";
    case ISO_NO_MEASURE: return "NO_MEASURE";
    case ISO_BREAKDOWN:  return "BREAKDOWN";
    }
    return "NO_MEASURE";
}
