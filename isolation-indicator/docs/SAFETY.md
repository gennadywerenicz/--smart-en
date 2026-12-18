# Safety and installation

## The main points

- Installation on the high-voltage bus is for a specialist only, qualified to work on EVs, following the car manufacturer's procedure: disconnect, verify absence of voltage, discharge, PPE.
- The ordinary owner does not install the device and does not go inside it. His job is the scale.
- The device injects nothing into the car: no 500 V, no measurement signals. The divider current is about 0.4 mA at 400 V.
- Only a specialist measures insulation with a 500 V megohmmeter, on a removed battery on a bench. This device does not replace a megohmmeter.

## Under-hood installation

Gennady's idea, 2026-12-17: "this indicator under the hood behind plexiglass, with a lightning sign".

The main indicator is installed under the hood, next to the high-voltage bus, not in the cabin. The reason: the input dividers have no galvanic isolation, so high-voltage wires must not be run through the body into the cabin. The little box lives in the high-voltage zone; installation is by a specialist only.

- Sealed enclosure; the scale is visible through plexiglass without opening the box.
- On the lid, the standard yellow triangle with a lightning symbol and an explanation in words: what each lamp means and what to do on red. A lightning symbol alone explains nothing to an ordinary owner.
- Bright LEDs, readable in sunlight; plexiglass clouds and scratches over time — allow for that in the choice of material and brightness.
- Under the hood it is hot, wet and vibrating: choose the enclosure, mounting and cable glands for those conditions, not room conditions.
- Such an installation is a check at purchase, inspection and service: open the hood and the scale and the danger sign are visible at once. The owner does not open the hood daily, and the buzzer is harder to hear from under the hood.
- If a duplicate in the cabin is needed later, run only an isolated channel there (LEDs/signal through galvanic isolation), never wires from the dividers and never a non-isolated UART.

What this gives: at inspection the buyer sees the device and the scale with his own eyes, the device does not ask the factory system, and the high-voltage part stays short and under the hood.
What it does not give: daily monitoring from the cabin. That is a separate task for an isolated duplicate, if it is needed at all.

## Installation: three orange wires

Gennady's decision, 2026-12-17: "installation: three orange double-insulated wires, two to the inverter, one to ground".

Connection is by three orange double-insulated wires, like the factory high-voltage wiring. The orange colour tells any mechanic at once: high voltage, do not touch.

- Plus and minus to the inverter terminals, by a short route to the box under the hood. Nothing extra is run through the body.
- The third wire to chassis ground with a separate bolt onto clean metal, not under a random self-tapping screw. A solid contact, with a washer.
- Fuses at the very connection point on both HV wires, not at the box. If a wire chafes through on the body, the fuse burns, not the wiring.
- Routing like factory HV: in corrugated conduit, on clips, away from sharp edges and hot parts, with slack for vibration.
- Installation by a specialist only, following the car manufacturer's procedure (disconnect, verify absence of voltage, discharge, PPE). The dividers have no galvanic isolation; the box and wires are a high-voltage zone.

The honest boundary: voltage is present at the inverter only when the contactors are closed — the car ready or charging. Car asleep — the indicator honestly shows "not measuring", not green. On the box itself, words to that effect: look when the car is switched to ready. At inspection the buyer switches the car to ready and looks at the scale; a sleeping car proves nothing.

## Power: a fourth wire from the inverter

Gennady's decision, 2026-12-17: "take it from the inverter supply".

Device power is a fourth wire, an ordinary one, NOT orange (orange is only for high-voltage wires). +12 V is taken from the inverter's low-voltage supply (the inverter's control 12 V), NOT from the high-voltage bus and not through a divider from HV. A fuse at the very connection point; ground is already there via the third orange wire to the chassis.

The device is alive when the inverter is powered: ready or charging — exactly when there is voltage on the bus and the scale is looked at. Parked, the device is off and does not drain the 12 V battery.

An honest caveat: on the specific car, check whether the inverter supply is switched or permanent. If permanent, measure the device's quiescent current: the firmware has no sleep, and the device will consume power and blink "not measuring" around the clock. Then either find switched 12 V, or implement sleep in the firmware first.

## Instructions for the ordinary owner

> Look at the scale when the car is switched on.
> "Excellent" or "Good" — drive calmly.
> "On the edge" blinking — to a service within a week, do not charge in the rain.
> "Not measuring" blinking — the device knows nothing; do not trust the calm, show it to a specialist.
> "Breakdown" and beeping — do not drive, do not charge, do not touch the body with wet hands, call a tow truck.
> No lamp lit — the device is dead or has no power.
> No "excellent" — consider it unchecked.

## What the device cannot do

- It does not see symmetric leakage on both sides at once.
- It does not measure when the car is asleep and the contactors are open.
- It does not replace the factory IMD or diagnosis by a specialist.
