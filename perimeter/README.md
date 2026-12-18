# PERIMETER

**Idea and concept: Gennady Werenicz.**
Firmware implementation: Muse, Gennady's personal agent, to his specification.

Autonomous home protection with no cloud and no subscription. Toggle switches, buttons and LEDs instead of an app. The internet is needed only for photos to Telegram: without it, the alarm, the siren and the panel keep working.

> **Status: prototype.** The code builds and has been verified by compilation on ESP-IDF 5.3.2, but it has not yet been tested on real hardware.
> The Eye takes photos with its own camera into PSRAM, with no SD card and no third-party trail camera. Do not sell this to people before field trials: night operation, IR illumination, ESP-NOW range and battery life can only be checked in the field.

## What is in the system

| Unit | Hardware | What it does |
|---|---|---|
| Suitcase-Brain | ESP32-S3 N16R8, PCF8574 panel, siren | alarm, pairing, photos, Telegram, web status |
| Eye (main) | ESP32-C3 + a cheap trail camera | PIR wakes the C3, alarm to the Brain at once; after things go quiet the C3 takes over the SD card and sends new photos/videos in chunks |
| Eye (variant) | ESP32-S3 with PSRAM + OV2640/OV5640 camera | its own camera, JPEG straight into PSRAM, no SD |
| Node | ESP32-C3, ULN2003 + relays | gates, pump, heater, light, sensors: 5 inputs / 5 outputs |

Up to 32 units in total. A new unit is added with the pairing button, with no MAC addresses entered by hand.

## Repository structure

```text
perimeter/
├── apps/
│   ├── brain/          Suitcase-Brain, ESP32-S3
│   ├── eye_c3/         main Eye, ESP32-C3 + trail camera
│   ├── eye/            variant Eye, ESP32-S3 with camera into PSRAM
│   └── node/           Node, ESP32-C3
├── components/
│   └── perimeter_common/ ESP-NOW protocol and transport, shared by all
└── docs/
    ├── REVIEW.md       an honest review of the original specification and code: what was broken
    ├── HARDWARE.md     pins, power, SD, safety of the power stage
    ├── PROTOCOL.md     the ESP-NOW protocol and pairing
    └── USER_GUIDE.md   instructions for the owner, in large letters
```

## Building

You need ESP-IDF 5.3.x. Each unit is built separately:

```bash
. ~/esp/esp-idf/export.sh

cd apps/brain && idf.py set-target esp32s3 && idf.py build
cd ../eye_c3  && idf.py set-target esp32c3 && idf.py build
cd ../eye     && idf.py set-target esp32s3 && idf.py build
cd ../node    && idf.py set-target esp32c3 && idf.py build
```

Brain settings (Wi-Fi, Telegram) are in `idf.py menuconfig`, under the "PERIMETER: Brain" menu. The Node type is in the same place in its own project. Change the ESP-NOW encryption keys in menuconfig, the same way on every unit.

## Pairing a new unit

1. On the Brain, hold the PAIR button for 3 seconds. The pairing window stays open for 60 seconds.
2. On the Eye, hold the pairing button and switch the power on; on a Node, hold BOOT for 3 seconds.
3. The unit finds the Brain by itself by scanning channels, gets an ID and remembers the channel.
4. The unit's LED on the panel lights up, and a message arrives in Telegram.

Outside the pairing window the Brain does not accept other people's units.

## Principles

- The ALARM toggle switch outranks the bot. The bot does not switch the alarm at all.
- No internet — the alarm still works, photos are saved in the Brain's memory.
- Pairing only by button, and only within a 60-second window.
- The heater and the pump switch themselves off on a safety timer on the Node side.
- The web page only shows status: there are no passwords on it, and the gates cannot be controlled from a browser.

## Price and honesty

The "at parts cost" idea stays, but count honestly: sealed enclosures, power supplies, relays/contactors, fuses, cables, installation, and your time on support. What you sell a pensioner is not a board, but working protection and a person who will come if something breaks.
