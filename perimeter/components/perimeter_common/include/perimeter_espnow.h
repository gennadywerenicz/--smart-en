#pragma once

/*
 * ESP-NOW transport for all three unit types.
 *
 * The main rules that the original example broke and that are fixed here:
 *  1. Before sending to a specific MAC, the peer MUST be added
 *     with esp_now_add_peer(), otherwise esp_now_send() returns an error.
 *  2. The receive callback does nothing heavy: it only puts the packet
 *     in a queue. The siren, Telegram and photos are handled in a normal task.
 *  3. Packet length and CRC are checked before anything touches it.
 */

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "perimeter_protocol.h"

typedef struct {
    uint8_t mac[6];
    uint8_t len;
    uint8_t data[PERIMETER_MAX_PACKET];
} perimeter_rx_item_t;

/* Initialise ESP-NOW. Wi-Fi must already be up by this point
 * (STA or AP), and channel must match the Wi-Fi channel.
 * recv_queue is created by the caller: perimeter_rx_item_t elements. */
esp_err_t perimeter_espnow_init(uint8_t channel, QueueHandle_t recv_queue);

/* Add a peer if it is not there yet. encrypt=true enables ESP-NOW
 * encryption with the Kconfig key (CONFIG_PERIMETER_ESPNOW_LMK). */
esp_err_t perimeter_espnow_add_peer(const uint8_t mac[6], uint8_t channel,
                                   bool encrypt);

/* Send a ready packet. For broadcast, mac = FF:FF:FF:FF:FF:FF. */
esp_err_t perimeter_espnow_send_raw(const uint8_t mac[6],
                                   const perimeter_packet_t *pkt, size_t len);

/* Build and send a packet in one call. The caller maintains seq. */
esp_err_t perimeter_espnow_send(const uint8_t mac[6], uint8_t type,
                               uint8_t src_id, uint8_t dst_id, uint16_t seq,
                               const void *payload, uint16_t payload_len);
