#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Brain panel on two PCF8574s:
 *  - 0x20: toggle switches and buttons, contact to GND, 0 = active;
 *  - 0x21: LEDs, the PCF8574 sinks current, 0 = lit.
 * A toggle switch is a state, visible to the eye. A button is an action,
 * so in main.c buttons are handled on the edge, not on the level. */

esp_err_t panel_init(void);

/* Read the toggle-switch/button byte. false on an I2C error. */
bool panel_read(uint8_t *value);

/* Light the LEDs from an LED_BIT_* mask: bit=1 in the mask = lit. */
esp_err_t panel_set_leds(uint8_t led_mask);

/* Siren on a separate GPIO via a MOSFET. */
esp_err_t panel_siren_init(void);
void panel_siren_set(bool on);
