# Protocol to the logger

UART 115200 8N1, transmit only from the indicator to the logger, common GND. A frame once a second and immediately on state change:

```
$ISO,STATE,U+_mV,U-_mV,shift_per_mille,R_kOhm,flags*CRC16\r\n
```

Example: `$ISO,GOOD,180000,-220000,-100,4455,0*XXXX`

- STATE: EXCELLENT / GOOD / MARGINAL / NO_MEASURE / BREAKDOWN
- U+ and U- are the bus potentials to the chassis in millivolts, signed
- shift is D*1000, signed: plus = leakage on the plus side
- R_kOhm is the insulation resistance estimate, 0 = not estimated
- flags: bit0 = channel fault
- CRC16 is CRC-16/CCITT (poly 0x1021, init 0xFFFF) over the body between `$` and `*`, four uppercase hex digits
- At startup, one `$ISO,BOOT,1.0` frame

## What to add to the logger

The logger code was not changed in this project. For the logger to write the indicator into the common log, it needs:

1. A free UART RX at 115200 (or an RS485 port in listen mode, if the indicator is connected through an isolated transceiver — that is more correct for isolation between the devices).
2. A parser for the `$ISO,...` line with CRC16 checking, and a timeout: no frames for over 3 seconds — `ISO,NA` goes into the log, not the last value.
3. Writing the state into the common log with the same timestamp as CAN and the sensors.
4. Optionally: an alarm in the laptop program on BREAKDOWN and on transition to MARGINAL.

Isolation between the indicator and the logger: in the divider variant the indicator's GND is the car chassis, as is the logger's, but the indicator's HV zone must be physically separated; for a production variant, isolated RS485 or an optocoupler on the UART.
