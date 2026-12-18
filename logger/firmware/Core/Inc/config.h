#ifndef CONFIG_H
#define CONFIG_H
/* ============================================================
 * LOGGER: all constants and module flags in one place.
 * Mechanism: hardware grows module by module. A module disabled by its flag -
 * the firmware builds without it, and an honest note is written to the log,
 * "module absent", not zeros. Fitted the hardware - flip 1 flag.
 * ============================================================ */

/* --- Base modules (v1 hardware) --- */
#define CFG_CAN_BUSES          3     /* three hardware FDCAN */
#define CFG_HALL_BATT          1     /* battery current Hall sensor */
#define CFG_V12                1     /* 12 V vehicle supply voltage */
#define CFG_DS18B20            1     /* temperatures, 1-Wire */
#define CFG_DS18B20_COUNT      3
#define CFG_ADXL345            1     /* vibration, I2C */
#define CFG_RS485_MODBUS       1     /* RS485 + Modbus RTU */
#define CFG_USB_CDC_LOG        1     /* log to the laptop over USB CDC */
#define CFG_SD_LOG             0     /* SD: reserve, see README TODO */

/* --- Bench option: high-voltage side (hardware later) --- */
#define CFG_PHASE_3PH          0     /* 3 phase currents + 3 phase voltages, angles */
#define CFG_PHASE_SAMPLE_HZ    10000 /* synchronous timer-triggered ADC sampling */

/* --- CAN --- */
#define CFG_CAN_AUTOBAUD       1     /* scan 125/250/500/1000 kbit/s */
#define CFG_CAN_FIXED_KBPS     500   /* if auto-detection is disabled */
#define CFG_CAN_AUTOBAUD_MS    400   /* listening window per baud rate */
#define CFG_DIAG_BUS           0     /* diagnostic bus: 0, 1 or 2 */
#define CFG_DIAG_TX_TIMEOUT_MS 1000

/* --- Sensors: calibration for the specific hardware --- */
/* Battery Hall sensor: sensor output 0..5 V, zero current = 2.5 V,
 * 2:1 divider at the ADC input, +-600 A range. Recalculate the
 * coefficients for your sensor and verify with a known current. */
#define CFG_HALL_ZERO_V        1.25f /* volts at the ADC at zero current */
#define CFG_HALL_A_PER_V       480.0f/* amps per volt at the ADC input */
/* 12 V: 10:1 divider (90k/10k), 3.3 V zener protection */
#define CFG_V12_DIVIDER        10.0f
/* Bench phase currents: Hall sensors, zero and scale as above, own values */
#define CFG_PHASE_I_ZERO_V     1.25f
#define CFG_PHASE_I_A_PER_V    200.0f
/* Bench phase voltages: ONLY isolated sensors of the
 * LEM LV 25-P type. The sensor output via a load resistor gives a
 * voltage at the ADC, zero = mid-scale. Scale: phase volts per
 * ADC volt; calibrate against a known voltage. */
#define CFG_PHASE_U_ZERO_V     1.65f
#define CFG_PHASE_U_V_PER_V    300.0f

/* --- RS485 / Modbus RTU --- */
#define CFG_RS485_BAUD         9600
#define CFG_MODBUS_POLL_MS     1000
/* Polling list: address, function, register, count.
 * Edit for your devices; example in rs485_modbus.c */
#define CFG_MODBUS_MAX_REGS    16

/* --- Scheduler, ms --- */
#define CFG_TASK_FAST_MS       10
#define CFG_TASK_SENS_MS       100
#define CFG_TASK_LOG_MS        1000

#define CFG_ADC_VREF           3.3f
#define CFG_FIRMWARE_VERSION   "1.0.0"
#endif
