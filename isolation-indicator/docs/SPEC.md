# Specification: isolation indicator

## Problem

The factory insulation monitoring system of a used EV may have been disabled before sale. An independent check and indication for the ordinary owner is needed.

## Decisions made during the review

1. No 500 V megohmmeter for the ordinary owner: in safety terms that is a test of a de-energised, disconnected circuit by a specialist; in a car it can burn electronics and shock a person. Measurement in operation only; we inject nothing.
2. 600 A Hall sensors will not catch a 30 mA current difference (a ~0.2 mV signal in noise). A differential toroid + fluxgate catches it, but is expensive.
3. The potential method, like insulation monitoring in switchgear in a control room: two high-impedance dividers from the bus plus/minus to the chassis; the potential shift shows the leakage.
4. Indication in words, 5 states: excellent, like new / good / satisfactory but on the edge / not measuring / breakdown. Fail-safe.
5. As simple and foolproof as possible, but honest: the "plug it into the charge port" variant was rejected — with the contactors open there is no voltage at the port, CP emulation does not close the DC contactors, and the result would be a false green.
6. The device is permanently installed: a specialist connects it to the bus once, after that the owner only looks at the scale.
7. A separate project on a cheap MCU (STM32G031), a supplement to the logger over UART.

## Firmware requirements

- Plain C, no FreeRTOS, a tick scheduler, watchdog.
- One `config.h`: thresholds, hysteresis, coefficients, pins.
- ADC averaging, self-check of the ADC and the 1.65 V reference, open-circuit detection.
- A frame to the logger once a second and on state change, with CRC16.
- A missing measurement is an honest "not measuring", not zeros and not green.

## Limitations

- Symmetric leakage on both sides is not seen by the potential method.
- The insulation resistance estimate is an order of magnitude, not a laboratory measurement.
- With the contactors open and the car asleep, the device shows "not measuring": that is honest, not a fault.
