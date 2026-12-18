# Review of the original specification and code: PERIMETER v3.0

The name and the idea are strong. Toggle switches instead of an app, local operation with no cloud, pairing by button, one Brain per house: all of that is right.

The code from the original message, however, would not have worked. Below is what exactly was broken, and what this repository does instead.

## Critical: the system would not have worked at all

1. **ESP-NOW without peers.** `esp_now_send()` to a specific MAC without a prior `esp_now_add_peer()` returns an error. In the original code only the broadcast peer was added: pairing ACKs, commands to Nodes and reports from the Eye would have reached nobody.
   *Fixed:* the transport adds a peer before sending, and at startup the Brain adds peers for all paired units.

2. **Wi-Fi channel versus ESP-NOW channel.** The Brain connected to the router (the router sets the channel), then did `WiFi.setChannel(1)`, while the Eyes and Nodes sat on channel 1. The ESP32 has one radio: either the Brain loses the router, or the units do not hear the Brain.
   *Fixed:* the router sets the channel; units learn it during pairing by scanning channels 1–13 and remember it.

3. **The Eye never reported motion.** ext1 wakeup was enabled, but the cause checked was `ESP_SLEEP_WAKEUP_EXT0`. The condition never held.
   *Fixed:* ext1 and the specific wakeup pin are checked.

4. **Tamper with inverted polarity.** The tamper switch was on a pull-up (opening = 0), while ext1 wakeup was set to `ANY_HIGH` on both pins.
   *Fixed:* the PIR and the tamper switch are both active high; the circuit is in HARDWARE.md.

5. **Pairing with no window.** The Brain accepted DISCOVERY at any moment: any neighbour with the same project would have paired his unit to your house.
   *Fixed:* pairing only for 60 seconds after the button on the Brain, and traffic is encrypted with the ESP-NOW keys from menuconfig.

## Photo: the main engineering problem

6. **Transfer with no re-request.** 200-byte chunks with an 8 ms delay and no acknowledgements: the radio loses packets, holes appear in the JPEG, the photo does not open. The size sent to Telegram was `totalChunks*200`, i.e. with garbage in the tail.
   *Fixed:* a bitmap of received chunks, a NACK with the list of lost ones, up to three re-send rounds, a CRC32 of the whole file, exact length.

7. **An SD card with two owners.** Cutting the trail camera's power with a MOSFET is not enough: the SD signal lines stay connected to both controllers, current flows through the inputs' protection diodes, the card may be in SDIO mode, and the trail camera's file system may be in the middle of a write. 1 kΩ resistors do not fix that.
   *Honestly:* the code has a switching sequence and control of an analogue bus switch, but this has to be tested on the specific trail camera model. See HARDWARE.md. The ban on a 74HC125/analogue switch in the specification is a mistake.

8. **C3 versus S3 in the Eye.** Photo chunks do not "choke" a C3: the packets are small. An S3 gives RAM headroom for the photo buffer, SD speed and USB debugging, but eats more in active mode and costs more. In this project the Eye is on an S3 by the author's decision, with an honest caveat in the code.

## Panel, Node, safety

9. **PCF8574 inputs.** For PCF8574 pins to work as inputs, 1s must be written into them. The original code did not do that. Buttons were handled by level every 200 ms: the gate command spammed for as long as you held the button.
   *Fixed:* input initialisation, buttons on the edge, pairing on hold.

10. **Node pins.** Inputs started at GPIO2 (a C3 strapping pin), outputs included GPIO0, the pairing button shared GPIO8 with the I2C SDA, the Node type was hard-coded as "Gates", and the jumpers were never read.
    *Fixed:* a pin map with the conflicts explained, the type from menuconfig.

11. **Web interface.** No password, with the Wi-Fi password and the bot token right in the HTML, and gate control by link. Anyone on the local network is the owner of the house.
    *Fixed:* the web page only shows status, there are no passwords on the page.

12. **Heater and gates with no safety net.** An output could stay on forever if the Brain hung. The ULN2003 was called the power stage.
    *Fixed:* automatic switch-off on the Node side, an absolute 30-minute limit, and relay/contactor, fuse and isolation in the documentation.

13. **Blocking in the callback.** A siren `delay(10000)` and sending to Telegram right in the ESP-NOW callback: for that time the radio and the packet queue stand still.
    *Fixed:* the callback puts the packet in a queue; everything else runs in tasks.

14. **Small things that bite.** The Eye battery was a constant 90%. Packet length was not checked before casting. `setInsecure()` disabled verification of Telegram's certificate. A 10 µA sleep current was promised for the board, not the chip: a dev board's regulator and LEDs will eat many times more.

## What still has to be tested on hardware

- The specific trail camera model: SD mode, behaviour on power cut, JPEG write-completion time, bus isolation.
- ESP-NOW range in a real house/yard, and photo losses at distance.
- The Eye's sleep consumption on the chosen board, and battery life on AAs.
- The PCF8574 panel, the siren, and Node relays under a real load.
- The honest price of the kit: enclosures, power, relays, cables, installation, support.
