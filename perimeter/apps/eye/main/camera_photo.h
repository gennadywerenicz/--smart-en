#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/*
 * Photo straight into PSRAM.
 *
 * The OV2640/OV5640 camera delivers a ready JPEG, the driver puts it
 * in a frame buffer in PSRAM (CAMERA_FB_IN_PSRAM). From there chunks go
 * to the Brain over ESP-NOW. There is no SD card, file system or third-party trail camera
 * in this chain at all.
 *
 * The honest price of the decision: your own camera means your own lens, your own
 * IR illumination for the night and your own enclosure. A ready trail camera gave all that
 * ready-made, but its SD could not be shared reliably.
 */

/* Take a shot. out_buf points into the PSRAM frame buffer,
 * release it only via camera_photo_release(). */
esp_err_t camera_photo_capture(const uint8_t **out_buf, size_t *out_len);
void camera_photo_release(void);
