# PERIMETER protocol

The transport is ESP-NOW, packets up to 250 bytes. The format and the structures are in `components/perimeter_common/include/perimeter_protocol.h`.

## Packet header

Magic "PR", version, type, sender and recipient IDs, sequence number, payload length, CRC16. Packets with a wrong length, magic or CRC are discarded before processing. The sender is identified by MAC address, not by the ID field.

## Message types

| Type | Direction | Meaning |
|---|---|---|
| DISCOVERY | unit → broadcast | looking for the Brain, only during pairing |
| PAIR_ACK | Brain → unit | your ID and channel |
| TRIGGER | Eye → Brain | motion from the PIR |
| TAMPER | Eye → Brain | enclosure opened |
| HEARTBEAT | unit → Brain | alive, battery, inputs |
| STATUS | Node → Brain | inputs/outputs changed |
| COMMAND | Brain → Node | output mask + pulse time |
| ACK | Node → Brain | command applied |
| PHOTO_BEGIN/CHUNK/END | Eye → Brain | photo in 192-byte chunks |
| PHOTO_NACK | Brain → Eye | list of lost chunks |
| PHOTO_DONE | Brain → Eye | photo received whole, CRC matched |

## Channel

The ESP32 has one radio. If the Brain is connected to the home router, the ESP-NOW channel equals the router channel. During pairing a new unit scans channels 1–13, the Brain answers on its own channel, and the unit remembers it in NVS. Changed the router or its channel — re-pair the units with the button.

## Pairing and encryption

DISCOVERY is accepted only within the 60-second window after the PAIR button on the Brain. Traffic after pairing is encrypted with the ESP-NOW keys (PMK/LMK in menuconfig; change the defaults the same way on every unit).

## Photo

The Eye sends chunks in windows of 16 with pauses, then PHOTO_END. The Brain answers PHOTO_DONE, or a NACK with the list of lost chunks (up to 32 per packet). The Eye re-sends the lost ones, up to three rounds. The finale is a CRC32 of the whole JPEG. The photo is saved in the Brain's FAT memory until it is sent to Telegram.
