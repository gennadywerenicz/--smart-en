#include "perimeter_espnow.h"

#include <string.h>

#include "esp_log.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "sdkconfig.h"

static const char *TAG = "perimeter_espnow";
static QueueHandle_t s_rx_queue;

static void on_recv(const esp_now_recv_info_t *info,
                    const uint8_t *data, int len)
{
    if (info == NULL || data == NULL || s_rx_queue == NULL) {
        return;
    }
    if (!perimeter_packet_valid(data, (size_t)len)) {
        return;  /* foreign or corrupt packet: silently discard */
    }
    perimeter_rx_item_t item;
    memcpy(item.mac, info->src_addr, 6);
    item.len = (uint8_t)len;
    memcpy(item.data, data, len);
    /* Queue full - the packet is lost, but the callback does not block.
     * For a photo that is fine: a NACK will re-request the lost chunks. */
    xQueueSend(s_rx_queue, &item, 0);
}

esp_err_t perimeter_espnow_init(uint8_t channel, QueueHandle_t recv_queue)
{
    s_rx_queue = recv_queue;

    esp_err_t err = esp_now_init();
    if (err != ESP_OK) {
        return err;
    }

#ifdef CONFIG_PERIMETER_ESPNOW_PMK
    /* The PMK is the shared key from which peer encryption keys are derived.
     * The Kconfig default is for learning; for a real house change it
     * the same way on every unit. */
    err = esp_now_set_pmk((const uint8_t *)CONFIG_PERIMETER_ESPNOW_PMK);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "PMK was not set: %s", esp_err_to_name(err));
    }
#endif

    err = esp_now_register_recv_cb(on_recv);
    if (err != ESP_OK) {
        return err;
    }

    /* The broadcast peer is needed for DISCOVERY during pairing. */
    static const uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    return perimeter_espnow_add_peer(broadcast, channel, false);
}

esp_err_t perimeter_espnow_add_peer(const uint8_t mac[6], uint8_t channel,
                                   bool encrypt)
{
    if (esp_now_is_peer_exist(mac)) {
        return ESP_OK;
    }
    esp_now_peer_info_t peer = {
        .channel = channel,
        .ifidx = WIFI_IF_STA,
        .encrypt = encrypt,
    };
    memcpy(peer.peer_addr, mac, 6);
#ifdef CONFIG_PERIMETER_ESPNOW_LMK
    if (encrypt) {
        memcpy(peer.lmk, CONFIG_PERIMETER_ESPNOW_LMK, ESP_NOW_KEY_LEN);
    }
#endif
    return esp_now_add_peer(&peer);
}

esp_err_t perimeter_espnow_send_raw(const uint8_t mac[6],
                                   const perimeter_packet_t *pkt, size_t len)
{
    return esp_now_send(mac, (const uint8_t *)pkt, len);
}

esp_err_t perimeter_espnow_send(const uint8_t mac[6], uint8_t type,
                               uint8_t src_id, uint8_t dst_id, uint16_t seq,
                               const void *payload, uint16_t payload_len)
{
    perimeter_packet_t pkt;
    size_t len = perimeter_packet_build(&pkt, type, src_id, dst_id, seq,
                                       payload, payload_len);
    if (len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    return perimeter_espnow_send_raw(mac, &pkt, len);
}
