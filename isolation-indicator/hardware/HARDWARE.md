# Hardware

## Choice of MCU

STM32G031K8T6, LQFP32, roughly 1–2 €. Why this one: the same arm-none-eabi toolchain and the same ecosystem as the G474 in the logger; a 12-bit ADC, USART, watchdog, 64 KB flash and 8 KB RAM with headroom; register-level firmware with no HAL takes a few kilobytes. The G030 is a few cents cheaper, but the G031 has more flash and is easier to buy retail; the C011 is cheaper still, but poorer in peripherals and less available. Check the exact price when ordering.

## Connection diagram

```
HV+ ──[HV fuse]──[330k]──[330k]──[330k]──┬── PA0 (ADC IN0)
                                          ├─[3.3k]─ 1.65 V (reference)
                                          └─ protection: diodes to 3.3 V/GND, TVS
HV- ──[HV fuse]──[330k]──[330k]──[330k]──┬── PA1 (ADC IN1)
                                          ├─[3.3k]─ 1.65 V
                                          └─ protection
1.65 V reference: 10k/10k divider from 3.3 V + MCP6001 buffer, output also to PA3
Chassis: device GND bolted to the chassis, solid contact, with a washer
PA2 USART2 TX ──> logger (RX), common GND, 115200
PB0..PB4 scale LEDs through 1k, PB5 buzzer through a transistor
Power: +12 V from the inverter low-voltage supply (control 12 V,
       NOT the high-voltage bus) -> 1 A fuse at the connection
       point -> reverse-polarity protection -> TVS ->
       3.3 V regulator. Ordinary wire, not orange.
SWD: PA13/PA14 + NRST to the programming connector
```

Biasing the dividers to the 1.65 V reference is needed because the bus minus is negative relative to the chassis, and the ADC does not measure negative voltages. Divider ratio 301, bus range roughly ±450 V.

## Honestly about the high-voltage part on the board

Dividers straight into the ADC mean: there is a high-voltage zone on the board. Requirements without which the board must not be made:

- The HV zone is separated from the low-voltage zone by a slot in the board and a gap; for 400–800 V working isolation, calculate clearances and creepage distances to the applicable standard, not "by eye" — the order is millimetres, not fractions.
- Divider resistors are high-voltage types, three in series, so that the breakdown of one does not put the full voltage on the ADC. Power rating with margin: with an insulation breakdown on one side, almost the whole bus voltage can appear across a divider.
- HV fuses in each leg, rated for the bus voltage.
- The UART to the logger and SWD are in the low-voltage zone, far from HV. Do not connect a laptop by USB to this device directly: only through the logger or an isolated adapter.
- IP65 enclosure, HV entries with cable insulated for the bus voltage, no exposed terminals.
- Installation site is under the hood, next to the bus (see `docs/SAFETY.md`): a sealed enclosure with the scale behind plexiglass, the yellow triangle with a lightning symbol and words on the lid, bright LEDs readable in sunlight and through plexiglass clouded over time. Mounting and cable glands for the heat, moisture and vibration of the engine compartment, not room conditions.

## Installation wiring

Gennady's decision, 2026-12-17: three orange double-insulated wires, two to the inverter, one to ground.

- Plus and minus are orange double-insulated wires to the inverter terminals, a short route to the box under the hood.
- Ground is the third orange wire with a separate bolt onto clean chassis metal, contact with a washer, not under a random self-tapping screw.
- HV fuses at the very connection point on both wires, rated for the bus voltage, not at the box.
- Routing like factory HV: corrugated conduit, clips, away from sharp edges and hot parts, slack for vibration; sealed enclosure entries.
- Voltage is present at the inverter only with the contactors closed (ready/charging); car asleep — the device shows "not measuring". Words on the box: look when the car is switched to ready. Details in `docs/SAFETY.md`, section "Installation: three orange wires".
- Power is a fourth wire, ordinary, not orange: +12 V from the inverter's low-voltage supply (control 12 V), not from the HV bus and not through a divider from HV. A fuse at the connection point; ground is already there via the third wire. The device is alive when the inverter is powered; parked, it does not drain the 12 V battery. If on the specific car the inverter supply is permanent rather than switched, check the quiescent current: the firmware has no sleep.

## Honestly about galvanic isolation

The input in this project is dividers only; there is NO galvanic isolation. Current sensors of the LEM LV 25-P type do NOT suit this and must not be ordered for this device: such a sensor measures the primary current (10 mA nominal) through an external resistor, and for a ~200 V bus-to-chassis measurement the resistor comes out at ~20 kΩ between bus and chassis — the sensor itself loads the pole insulation to 20 kΩ, below the factory IMD threshold, and the potential method dies.

If galvanic isolation is needed later, the right path is an isolated amplifier or an isolated ADC behind the same high-impedance divider. That is a separate development; it is not in this project.

## Parts list, approximate

| Part | Qty | Price |
|---|---|---|
| STM32G031K8T6 | 1 | 1–2 € |
| 330 kΩ high-voltage resistors | 6 | 1–2 € |
| 3.3 kΩ, 10 kΩ, 1 kΩ resistors | set | 1 € |
| MCP6001 (reference buffer) | 1 | 0.5 € |
| HV fuses | 2 | 2–4 € |
| 3.3 V regulator, TVS, protection diodes | set | 2 € |
| LEDs, 5 colours, buzzer, transistor | set | 2 € |
| IP65 enclosure, connectors, cable | set | 5–8 € |
| Board | 1 | 3–10 € |
| **Total with dividers** | | **~20–35 €** |

Prices are approximate; check when ordering.
