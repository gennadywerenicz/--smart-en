# Specification — LOGGER

## Purpose
A universal device for any electric vehicle: record raw
CAN bus data and independent physical measurements, then analyse
them on a laptop. Not tied to one brand.

## Decisions made by the owner
- There is no high-voltage part in the base device.
  A home-built megohmmeter and a 1000 V divider into the ADC are prohibited as unsafe.
- CAN is connected behind the gateway; transmission is needed for a diagnostic
  session, but only in a separate mode on a deliberate command.
- The bench option is built into the firmware from the start, hardware later:
  3 phase currents and voltages, angles between them; voltage only
  via isolated sensors of the LEM LV 25-P type.
- RS485 with Modbus RTU.
- The log is written to the laptop over USB.

## Architecture
- Nucleo-G474RE, plain C, HAL+LL, no FreeRTOS, HAL_GetTick.
- 3 FDCAN: listen-only by default, automatic baud-rate detection,
  diagnostic TX on one bus, hardware lockout via EN.
- Sensors: battery Hall sensor, 12 V, DS18B20, ADXL345.
- Isolated RS485, Modbus RTU master + listening.
- USB CDC to the laptop, one unified log format with CRC16.
- All pins in gpio.h, all constants and module flags in config.h.

## Log format
Line: `t_ms,TYPE,fields*CRC16\r\n`, CRC16-CCITT over the line up to `*`.
- CAN: `t,CAN,bus,ID_hex,ext,length,data_hex`
- DIAG: `t,DIAG,ID_hex,length,data_hex` (assembled ISO-TP response)
- SENS: `t,SENS,current_A,12V,temp1,temp2,temp3,vibration_g` (NA = absent)
- PHASE: `t,PHASE,Ia,Ib,Ic,Ua,Ub,Uc,|I|,|U|,phi_deg` or `PHASE,NA`
- RS485: `t,RS485,length,crc_ok,data_hex`
- EVT: service events (BOOT, DIAG_ON/OFF, STATUS)
