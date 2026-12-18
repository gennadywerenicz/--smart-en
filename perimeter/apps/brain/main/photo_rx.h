#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "perimeter_protocol.h"

/*
 * Receiving a photo in chunks over ESP-NOW, re-requesting the lost ones.
 *
 * Radio loses packets. That is not a fault, it is normal. Therefore:
 *  - the Eye sends chunks in windows and waits;
 *  - the Brain keeps a bitmap of received chunks;
 *  - on PHOTO_END the Brain answers with a NACK listing the lost ones;
 *  - the Eye re-sends only those, up to three rounds;
 *  - at the end, a CRC32 of the whole file checks the JPEG is not corrupt.
 * Without this, as in the original example, every tenth photo would arrive
 * with holes and would not open.
 */

typedef enum {
    PHOTO_RX_IDLE,
    PHOTO_RX_RECEIVING,
    PHOTO_RX_COMPLETE,
    PHOTO_RX_FAILED,
} photo_rx_state_t;

esp_err_t photo_rx_begin(uint8_t eye_id, const perimeter_photo_begin_t *begin);
void photo_rx_chunk(const perimeter_photo_chunk_t *chunk, uint16_t payload_len);

/* After PHOTO_END: fill in the NACK. Returns the number of lost chunks.
 * 0 lost + a correct CRC32 = the photo is ready, see photo_rx_data(). */
int photo_rx_finish(perimeter_photo_nack_t *nack_out);

photo_rx_state_t photo_rx_state(void);
const uint8_t *photo_rx_data(size_t *len);
uint8_t photo_rx_eye_id(void);
void photo_rx_reset(void);
