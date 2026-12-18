# Safety

1. No home-built high-voltage measurements.
   Insulation comes only from the car's own data. On the bench, phase voltage
   only via isolated LEM LV type sensors, with clearances on the board.
2. CAN: listen-only by default. Enable diagnostic mode
   only on a stationary car, deliberately, by button or command.
   No frame spoofing and no writes to control units.
3. Do not fit 120 Ω terminators on the car's buses: the terminator
   jumpers stay open until the opposite is proven for the bench.
4. 12 V supply: fuse, reverse-polarity and surge protection.
   The device must not drain the 12 V battery or wake the car:
   close the diagnostic session (DIAG OFF).
5. PB8 is BOOT0: its level at start-up must be checked on the breadboard,
   otherwise the board will go into the bootloader instead of the firmware.
6. The charging connector is checked with a portable sensor after
   disconnecting; the instruction is in the laptop program.
7. Brakes, steering, airbags — observation over CAN only.
