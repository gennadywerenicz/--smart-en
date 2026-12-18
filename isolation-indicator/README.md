# ISOLATION INDICATOR

> ## ⚠️ WARNING
>
> **There is NO galvanic isolation.** The input is high-impedance dividers straight from the high-voltage bus, and there is a high-voltage zone on the board.
> **Installation and connection to the bus are for a specialist only**, qualified for high-voltage work. Do not connect a laptop or UART directly — only through galvanic isolation. This is an experimental project, NOT tested on hardware. Do not repeat it without understanding the risks; see `docs/SAFETY.md`.
>
> **Idea: Gennady Werenicz.**

**Idea and concept: Gennady Werenicz. Implementation: Muse, Gennady's personal agent, to his specification.**

An independent, permanently installed EV isolation indicator for the ordinary owner. A supplement to the LOGGER project, but a separate device on a cheap MCU.

## Why

The factory isolation lockout can be disabled by tinkerers before a used EV is sold. The buyer does not know the insulation is bad, and the factory system stays silent. This device does not ask the factory system: it measures the bus potential to the chassis itself and shows the state on a scale, in words.

## Principle

Like insulation monitoring in switchgear in a control room: two high-impedance dividers from the positive and negative of the high-voltage bus to the chassis. Insulation intact — the chassis sits in the middle, U+ = -U-. Leakage on one side pulls the chassis towards that bus rail, and the potential shift grows. We inject nothing: no 500 V megohmmeter; the car itself provides the voltage, and the divider current is about 0.4 mA at 400 V.

The blind spot of the method: symmetric leakage on both sides produces no shift and is not seen by the device. That is a limitation of the potential method, not of the firmware.

## Scale

| State | Shift \|D\| | Insulation estimate | What to do |
|---|---|---|---|
| Excellent, like new | < 5% | > ~9 MΩ | drive calmly |
| Good | 5–15% | ~3–9 MΩ | drive, mention it at the service |
| Satisfactory, on the edge (blinking) | 15–35% | ~1–3 MΩ | go to a service, do not charge in the rain |
| Not measuring (blinking) | — | unknown | do not trust it: no bus voltage, or a channel fault |
| Breakdown + buzzer | > 35% | < ~1 MΩ | do not drive, do not charge, tow truck |

Fail-safe: no "excellent" — we do not drive. A broken channel, a dead reference, no bus voltage — an honest "not measuring", not a false green.

## Installation

The main indicator is installed under the hood behind plexiglass, next to the high-voltage bus, with the standard yellow triangle with a lightning symbol and an explanation in words. High-voltage wires are not run into the cabin: the dividers have no isolation. Connection is by three orange double-insulated wires: plus and minus to the inverter terminals, the third to chassis ground, with fuses at the connection point. Power is a fourth wire, an ordinary one, not orange: +12 V from the inverter's low-voltage supply, not from the high-voltage bus. Voltage is present at the inverter only with the contactors closed; a sleeping car shows "not measuring". Details in `docs/SAFETY.md`, sections "Under-hood installation", "Installation: three orange wires" and "Power".

## Contents

- `firmware/` — STM32G031K8T6 firmware on registers, no HAL and no FreeRTOS, watchdog, one `config.h` with all thresholds.
- `hardware/HARDWARE.md` — connection diagram, parts, HV layout.
- `docs/SPEC.md` — specification and decisions.
- `docs/SAFETY.md` — safety and installation by a specialist.
- `docs/LOGGER-PROTOCOL.md` — UART protocol to the logger.

## Building

```
cd firmware
make        # needs arm-none-eabi-gcc
make flash  # needs st-flash and an ST-LINK over SWD
```

## Status

The firmware builds; the evaluation logic has been checked by tests on a computer. There have been no hardware tests. Installation on the high-voltage bus is for a specialist only; see `docs/SAFETY.md`.
