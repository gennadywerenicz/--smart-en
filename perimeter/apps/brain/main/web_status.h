#pragma once

#include <stdbool.h>
#include "esp_err.h"

/*
 * Local web status page. Read-only, no control:
 * in the original example anyone on the local network could open the gates,
 * switch off the siren and see the Wi-Fi password and bot token in the HTML.
 * Here there are no passwords on the page, and control is by panel and bot.
 */

typedef struct {
    bool guard_on;
    bool siren_allowed;
    bool wifi_connected;
    int node_count;
} web_status_t;

esp_err_t web_status_start(void);
void web_status_update(const web_status_t *status);
