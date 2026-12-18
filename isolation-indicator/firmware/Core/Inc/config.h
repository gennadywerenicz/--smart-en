#ifndef CONFIG_H
#define CONFIG_H
/* All thresholds, coefficients and pins live only here.
 * Change the hardware or the thresholds — edit this file, not code all over the project. */

/* --- Analogue input ---
 * Each channel divider: HV -> [3 x 330 kohm in series, high-voltage] -> ADC node ->
 * 3.3 kohm -> 1.65 V reference (mid-supply, op-amp buffer).
 * The mid-point bias is needed because the bus minus is negative to the chassis,
 * and the ADC does not measure negative voltages.
 * U_hv = (U_adc - 1.65 V) * (R_top + R_bottom) / R_bottom, R_top=990 kohm, R_bottom=3.3 kohm => 301.
 * Calibrate against reality on the bench. */
#define CFG_DIVIDER_RATIO_X100   30100   /* 301.00 */
#define CFG_MIDREF_MV            1650
#define CFG_ADC_VREF_MV          3300
#define CFG_ADC_FULL_SCALE       4095

/* Divider resistance to the chassis, kohm. The order matters: it is comparable to the insulation
 * thresholds (0.5-10 Mohm), otherwise the shift is either invisible or goes straight to breakdown.
 * Divider current at 400 V: ~0.4 mA. */
#define CFG_DIVIDER_TO_CHASSIS_KOHM 990

/* --- State thresholds by |D|, where D = (U+ + U-) / (U+ - U-), in per mille ---
 * D=0: chassis exactly in the middle. |D| grows with leakage on one side. */
#define CFG_D_EXCELLENT_PERMILLE 50    /* <5%  excellent, like new */
#define CFG_D_GOOD_PERMILLE      150   /* <15% good */
#define CFG_D_MARGINAL_PERMILLE  350   /* <35% satisfactory, on the edge; above that, breakdown */
#define CFG_D_HYSTERESIS_PERMILLE 20   /* 2% hysteresis so the scale does not jitter at a boundary */

/* Below this bus voltage we assume: contactors open, nothing to measure. */
#define CFG_MIN_BUS_VOLTAGE_V    50
/* Above this, an input fault (open lower resistor, divider breakdown). */
#define CFG_MAX_BUS_VOLTAGE_V    1000

/* --- Periods, ms --- */
#define CFG_SAMPLE_PERIOD_MS     10
#define CFG_EVAL_PERIOD_MS       100
#define CFG_UART_PERIOD_MS       1000
#define CFG_AVG_SAMPLES          32    /* ADC averaging, ~320 ms window */

/* --- Pins (STM32G031K8T6, LQFP32) ---
 * PA0 = ADC IN0, U+ channel; PA1 = ADC IN1, U- channel; PA3 = ADC IN3, 1.65 V reference check
 * PA2 = USART2 TX to the logger (AF1)
 * PB0..PB4 = scale LEDs, PB5 = buzzer through a transistor */
#define CFG_LED_PORT_BASE  0x50000400UL /* GPIOB */
#define CFG_LED_EXCELLENT  0
#define CFG_LED_GOOD       1
#define CFG_LED_MARGINAL   2
#define CFG_LED_NO_MEASURE 3
#define CFG_LED_BREAKDOWN  4
#define CFG_BUZZER_PIN     5

#define CFG_UART_BAUD      115200
#define CFG_FIRMWARE_VERSION "1.0"
#endif
