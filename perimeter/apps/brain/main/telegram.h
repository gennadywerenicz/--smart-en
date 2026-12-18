#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/*
 * The Brain's Telegram bot. Works only if there is internet and the
 * token and chat ID are set in menuconfig. The alarm does NOT depend on Telegram:
 * no internet - the siren and panel work, the photo waits in FAT storage.
 *
 * Bot commands are deliberately limited: /status, /gates, /pump_on,
 * /pump_off, /light_on, /light_off. The bot CANNOT switch the alarm on/off:
 * the panel toggle switch outranks it, as in the specification.
 */

bool telegram_enabled(void);
esp_err_t telegram_send_text(const char *text);
esp_err_t telegram_send_photo(const uint8_t *jpeg, size_t len,
                              const char *caption);

/* Poll the bot once. Returns a command string like "/status"
 * into the cmd_out buffer, or ESP_ERR_NOT_FOUND if there are no commands. */
esp_err_t telegram_poll_command(char *cmd_out, size_t cmd_out_len);
