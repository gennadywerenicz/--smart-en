# PERIMETER hardware

## Brain (ESP32-S3 N16R8)

- I2C: SDA=GPIO8, SCL=GPIO9. The PCF8574 for buttons/toggle switches is at address 0x20, the PCF8574 for LEDs at 0x21. External 4.7 kΩ pull-ups on SDA/SCL to 3.3 V; the weak internal ones may not be enough for a panel on wires.
- Siren: GPIO10 → resistor → MOSFET gate → 12 V siren, with a diode across the siren. The siren has its own power supply; the grounds are common.
- Toggle switches and buttons short the PCF8574 inputs to GND.

## Eye (ESP32-S3 with PSRAM + OV2640/OV5640 camera)

The trail camera as a separate device was removed by the author's decision: somebody else's trail camera physically cannot write into the PSRAM of our S3, and sharing its SD card between two controllers was the main risk of the project. Instead the camera is our own, and the JPEG lands directly in a frame buffer in PSRAM.

Camera pins are the common ESP32-S3-CAM board layout (Freenove and clones); check against the schematic of your board:
XCLK=GPIO15, SIOD=GPIO4, SIOC=GPIO5, Y9..Y2=GPIO16,17,18,12,10,8,9,11,
VSYNC=GPIO6, HREF=GPIO7, PCLK=GPIO13.
PIR=GPIO1, tamper=GPIO2, pairing=GPIO21, IR illumination=GPIO48 via a MOSFET, battery through a 1:2 divider into GPIO3.

- The PIR and the tamper switch are active high (3.3 V when triggered).
- Default resolution SVGA 800x600, JPEG quality 12: over ESP-NOW such a photo travels noticeably faster than a megapixel one.
- The first frames after the sensor starts are discarded: the exposure has not settled yet.
- At night you need IR illumination and a lens with no IR filter, or with a switchable filter, otherwise night photos will be black. That is what a ready-made trail camera gave you out of the box, and now it is your problem.
- Enclosure: sealing, a window for the lens and the PIR, protection against condensation.

### Eye power

The deep-sleep current of the ESP32-S3 chip is microamps, but the board decides everything: the regulator, the power LED and the USB bridge can eat milliamps. A battery-powered Eye needs a board with no extra consumers, or its own regulator with a low quiescent current. Measure the current of the assembled Eye, not from the datasheet. The camera in active mode eats hundreds of milliamps: the batteries must hold the peak for the duration of the shot and the photo transfer.

## Node (ESP32-C3)

Inputs (dry contact to GND): GPIO3,4,5,6,7.
Outputs via a ULN2003 to relays: GPIO10,20,21,0,1.
Pairing button: GPIO9 (BOOT).

- GPIO2,8,9 are C3 strapping pins; we do not hang inputs/outputs on them.
- GPIO18/19 are USB, do not touch them. GPIO20/21 are UART0, given over to outputs; the console is then on USB Serial/JTAG.
- On some boards GPIO0/1 are taken by the 32 kHz crystal — check your board.
- The ULN2003 drives relays, not the load. The heater, pump and gates are switched by a relay/contactor rated for the current, with a fuse. Mains 220 V only through ready-made isolated modules in an enclosure, with no home-made live tracks next to the low-voltage part.

## Safety of people

The siren, gates, pump and heater are a responsibility towards the pensioner you installed this for. Fuses, enclosures, no exposed 220 V, automatic heater switch-off, and testing on your own house before other people's are mandatory.
