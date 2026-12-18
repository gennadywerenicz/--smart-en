#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "perimeter_protocol.h"

/*
 * Receiving a file from the trail camera SD, from the C3 Eye.
 *
 * We do not put video into PSRAM whole: chunks are streamed into FAT
 * at their offsets, a bitmap remembers the received ones, the lost ones
 * are re-requested with a NACK. At the end the file CRC32 is verified by reading.
 */

esp_err_t file_rx_begin(uint8_t eye_id, const perimeter_file_begin_t *begin);
void file_rx_chunk(const perimeter_file_chunk_t *chunk, uint16_t payload_len);

/* After FILE_END: fill in the NACK. 0 = file received whole and CRC correct,
 * >0 = that many chunks lost, <0 = error. */
int file_rx_finish(perimeter_file_nack_t *nack_out);

bool file_rx_is_photo(void);
const char *file_rx_path(void);
uint8_t file_rx_eye_id(void);
void file_rx_reset(void);
