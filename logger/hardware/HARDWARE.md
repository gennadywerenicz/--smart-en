# LOGGER hardware

Core: Nucleo-G474RE (already on hand). ADXL345 vibration sensor already on hand.
Everything else is modules on a breadboard; a custom board after testing.

## Pin map (checked for conflicts)

| Function | Pin | Note |
|---|---|---|
| FDCAN1 RX/TX | PB8/PB9 | PA11/PA12 taken by USB. PB8 = BOOT0, see below |
| FDCAN2 RX/TX | PB12/PB13 | AF9 |
| FDCAN3 RX/TX | PB4/PB3 | AF11, JTAG pins, SWD retained |
| CAN1/2/3 transceiver EN | PC6/PC7/PC8 | 10k pull-down: TX disabled by default |
| USB DM/DP | PA11/PA12 | separate USB connector, not the Nucleo connector |
| Battery Hall sensor | PA0 | ADC1_IN1, 2:1 divider from the sensor output |
| 12 V | PA1 | ADC1_IN2, 90k/10k divider + 3.3 V zener |
| I2C2 ADXL345 SCL/SDA | PA9/PA8 | 4.7k pull-ups to 3.3 V |
| 1-Wire DS18B20 | PB2 | 4.7k pull-up to 3.3 V |
| RS485 TX/RX/DE | PC4/PC5/PB10 | USART1, isolated transceiver |
| SD (option) SPI3 | PC10/PC11/PC12, CS PB7 | do not touch PA5: Nucleo LED is there |
| Button / LED | PC13 / PA5 | standard Nucleo |
| Bench: phase currents | PB0/PB1/PC0 | phase Hall sensors |
| Bench: phase voltages | PC1/PC2/PC3 | LEM LV 25-P only, isolation |

**BOOT0 (PB8):** the CAN1 transceiver RX is high at idle. If PB8
is high at power-up, the MCU will go into the system bootloader.
Check on the breadboard: the BOOT0 jumper on the Nucleo; if needed,
fit a resistor/inverter or move FDCAN1 and leave PB8
for BOOT0 only. This is the first thing to check on hardware.

## Connecting the modules

### CAN, 3 identical channels
TJA1057T/3 transceiver (or SN65HVD230 at 3.3 V): TXD<-MCU TX,
RXD->MCU RX, EN/STB<-PC6/7/8 with a 10k pull-down to ground,
CANH/CANL to the connector, 120 Ω terminator via a jumper
(open by default). Protection: TVS on CANH/CANL to ground.
Connectors: OBD-II (6=CANH, 14=CANL of the diagnostic bus) and
separate CANH/CANL/GND terminals for tapping in behind the gateway.

### Power from the car's 12 V
1 A fuse -> reverse-polarity protection (diode/PMOS) ->
18-24 V TVS -> 12->5 V DC-DC -> Nucleo E5V. A separate
3.3 V regulator for the sensors if needed.

### Battery current Hall sensor
Clamp-on sensor on the cable, 0-5 V output, zero at 2.5 V.
10k/10k divider to PA0, 100 nF capacitor at the ADC input.
Coefficients in config.h, calibrate with a known current.

### 12 V
90k/10k divider from the vehicle supply to PA1, 3.3 V zener and
a 100 nF capacitor across the lower resistor.

### DS18B20
3 pcs in sleeves on a lead, one portable for the charging connector.
PB2 bus, 4.7k pull-up. Fill in the ROM addresses in onewire.c
after reading them on the breadboard.

### RS485
Isolated ADM2582E transceiver (or a MAX485 on the breadboard without
isolation, for the bench only), 120 Ω terminator via jumper,
TVS protection on A/B. DE = PB10.

### Bench, high-voltage side (later, option)
3 phase Hall sensors + 3 LEM LV 25-P voltage sensors: primary
circuit via a resistor per the LEM datasheet, secondary to a load
resistor and an ADC input with zero shifted to mid-scale. Isolation barrier
on the board: slots, clearances no less than LEM requires.
No dividers straight into the ADC.

## Parts list and approximate prices

| Part | Qty | Price, € |
|---|---|---|
| Nucleo-G474RE | 1 | already on hand |
| ADXL345 module | 1 | already on hand |
| TJA1057T/3 CAN transceiver | 3 | 3 |
| 600 A clamp-on battery current Hall sensor | 1 | 12-18 |
| DS18B20 in a sleeve | 3 | 6 |
| Isolated RS485 ADM2582E | 1 | 6-9 |
| Automotive 12->5 V DC-DC | 1 | 4-6 |
| OBD-II connector, terminals, USB connector | set | 5 |
| Resistors, TVS, fuse, jumpers | set | 4 |
| Breadboard, wires | set | 5 |
| **Base total** | | **~45-60** |
| Bench: phase Hall sensors | 3 | 30-45 |
| Bench: LEM LV 25-P | 3 | 45-75 |

Prices are approximate, excluding delivery.

## Assembly and breadboard test order
1. Nucleo alone: flash it, LED blinks, USB COM port visible,
   BOOT line in the laptop program.
2. Check BOOT0/PB8: a restart must not go into the bootloader.
3. One CAN channel on a bench bus or a second board:
   automatic baud-rate detection, frames in the log, DIAG ON/OFF.
4. Sensors one by one: 12 V from a bench supply, Hall sensor with a known
   current, DS18B20, ADXL345 (NA in the log if disconnected).
5. RS485: a Modbus device or a second adapter, polling and log.
6. Only then the car: listen-only first, terminators
   open, diagnostics on a stationary car.
