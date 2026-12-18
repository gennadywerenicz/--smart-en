# LOGGER — a universal diagnostic logger for electric vehicles

Idea and concept: Gennady Werenicz.
Implementation: Muse, Gennady's personal agent, following his specification and decisions.

Core: Nucleo-G474RE (STM32G474RE). Plain C, HAL, no FreeRTOS,
a scheduler based on HAL_GetTick, no blocking in the main loop.

## The key safety decision

The base device has **no high-voltage part**: no home-built
500 V megohmmeter and no 0–1000 V divider into the ADC. Insulation is read from
the car's own data (the factory IMD via diagnostics). The high-voltage side
exists only as a bench option, and phase voltages there are measured
only with isolated sensors of the LEM LV 25-P type.

## What it can do

- 3 hardware FDCAN controllers, connected behind the gateway, automatic
  detection of 125/250/500/1000 kbit/s in listen-only mode.
- Listen-only (bus monitoring) by default: the device physically
  does not transmit. Transmission is only in diagnostic mode, by
  button or by a command from the laptop, and only on one bus.
  The transceiver EN lines are pulled down: reset/hang = TX dead.
- Raw log of CAN frames with timestamps to the laptop over USB CDC.
  Filtering at viewing time, not at recording time.
- Diagnostics: ISO-TP, basic OBD-II PIDs, UDS DID and DTC reading,
  TesterPresent. Read-only, no writes to control units.
- Sensors: battery current Hall sensor, 12 V, DS18B20 temperatures,
  ADXL345 vibration RMS.
- RS485 + Modbus RTU: master polling from a list, passive listening.
- One unified log format, CRC16-CCITT in every line, a missing
  sensor is honestly written as NA, not zero.
- A bench option is built into the firmware: 3 phase currents + 3 phase
  voltages, Clarke vectors, angles between current and voltage.
  Enabled by the CFG_PHASE_3PH flag in config.h; hardware comes later.

## Structure

```
logger/
  firmware/            STM32G474RE firmware
    Core/Inc/          config.h (all flags/constants), gpio.h (all pins)
    Core/Src/          main, can_bus, diag, sensors, onewire,
                       adxl345, phase, rs485_modbus, usb_cdc, logfmt
    USB_DEVICE/        USB CDC descriptors and low level
    Drivers/           official ST HAL/CMSIS/USB libraries
    Makefile           arm-none-eabi-gcc build
  tools/logger_pc.py   laptop program: receive, analyse, plot
  hardware/HARDWARE.md wiring, pins, parts, prices
  docs/SPECIFICATION.md technical specification
  docs/SAFETY.md       safety rules
```

## Building the firmware

arm-none-eabi-gcc is required (or STM32CubeIDE with the sources imported).

```
cd firmware
make            # build/logger.elf and logger.bin
make flash      # st-flash, or flash via CubeIDE/ST-LINK
```

Verified by building with arm-none-eabi-gcc 13.2: the firmware builds
in the base configuration (42 KB) and with CFG_PHASE_3PH=1 enabled.
Hardware testing on a Nucleo and on a car has not been done yet.

## Operation

1. Connect the device's USB to the laptop (a separate connector on PA11/PA12;
   the Nucleo connector is taken by ST-LINK); the device appears as a COM port.
2. `pip install -r tools/requirements.txt`
3. `python tools/logger_pc.py --port COM5 --out log1.csv`
4. Keyboard commands: `STATUS`, `DIAG ON`, `OBD 0C`,
   `DID 7E0 F190`, `DTC 7E0`, `DIAG OFF`.
5. Analysis: `python tools/logger_pc.py --analyze log1.csv --plot`

## Log format

`time_ms,TYPE,fields...*CRC16`
Types: CAN, DIAG, SENS, PHASE, RS485, EVT. Details in docs/SPECIFICATION.md.

## Honest TODO

- SD log: the CFG_SD_LOG flag exists, writing to the card is not implemented
  (FatFs + hardware testing needed). The main channel is USB.
- Phase module: calculations and channels are in place and build, but
  the synchronous timer-triggered ADC sampling and LEM/Hall calibration
  are done once the bench hardware exists, with an oscilloscope.
- DS18B20 ROM addresses to be filled in after the first run on the breadboard.
- Brand profiles (DID/DBC) — as cars are encountered, as files
  on the laptop side, not in the firmware.
