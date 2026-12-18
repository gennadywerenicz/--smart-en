#pragma once

/*
 * Brain: ESP32-S3 N16R8.
 * Panel on two PCF8574s over I2C: saves pins and simplifies wiring.
 * The siren is a separate GPIO via a MOSFET, not via the PCF8574:
 * the siren must stay controllable even if the I2C bus hangs.
 */
#define BRAIN_I2C_SDA_GPIO   GPIO_NUM_8
#define BRAIN_I2C_SCL_GPIO   GPIO_NUM_9
#define BRAIN_SIREN_GPIO     GPIO_NUM_10
#define BRAIN_STATUS_LED_GPIO GPIO_NUM_21

#define BRAIN_PCF_BUTTONS_ADDR 0x20
#define BRAIN_PCF_LEDS_ADDR    0x21

/* Button/toggle-switch PCF8574 bits. 0 = active (contact to GND). */
#define PANEL_BIT_GUARD      0  /* ALARM toggle switch */
#define PANEL_BIT_SIREN      1  /* SIREN allowed toggle switch */
#define PANEL_BIT_LIGHT      2  /* LIGHT toggle switch */
#define PANEL_BIT_PUMP       3  /* PUMP toggle switch */
#define PANEL_BIT_GATES_BTN  4  /* GATES button */
#define PANEL_BIT_HEATER_BTN 5  /* HEATER button */
#define PANEL_BIT_PHOTO_BTN  6  /* PHOTO button (requesting from the Eyes - protocol work in progress) */
#define PANEL_BIT_BIND_BTN   7  /* PAIR button, hold for 3 seconds */

/* LED PCF8574 bits. The PCF8574 sinks current: 0 = LED lit. */
#define LED_BIT_WIFI   0
#define LED_BIT_GUARD  1
#define LED_BIT_SIREN  2
#define LED_BIT_EYE1   3
#define LED_BIT_EYE2   4
#define LED_BIT_EYE3   5
#define LED_BIT_NODES  6
#define LED_BIT_ALARM  7

#define BRAIN_PAIRING_WINDOW_MS 60000
#define BRAIN_SIREN_TRIGGER_MS  10000
#define BRAIN_SIREN_TAMPER_MS   30000
#define BRAIN_EYE_LOST_S        (18 * 3600)
#define BRAIN_NODE_LOST_S       300
