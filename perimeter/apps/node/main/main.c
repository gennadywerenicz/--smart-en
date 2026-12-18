/*
 * PERIMETER: Node (ESP32-C3).
 *
 * Gates, pump, heater, light, sensors. Mains-powered, so it does not sleep:
 * it listens for Brain commands, reports inputs on change, and sends a heartbeat
 * once a minute.
 *
 * Safety nets the original example did not have:
 *  - the Brain peer is added before sending, otherwise ESP-NOW does not work;
 *  - a command is ACKed and applied only from the paired Brain;
 *  - an output with pulse_ms switches itself off, and any output no later than
 *    CONFIG_PERIMETER_NODE_MAX_ON_MS, even if the Brain hangs;
 *  - inputs with debounce, not raw polling every 100 ms.
 */

#include <string.h>

#include "app_config.h"
#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "perimeter_espnow.h"
#include "sdkconfig.h"

static const char *TAG = "node";

static const gpio_num_t s_in_gpios[NODE_IO_COUNT] = NODE_IN_GPIOS;
static const gpio_num_t s_out_gpios[NODE_IO_COUNT] = NODE_OUT_GPIOS;

static QueueHandle_t s_rx_queue;
static uint8_t s_my_id;
static uint8_t s_brain_mac[6];
static uint8_t s_channel = CONFIG_PERIMETER_CHANNEL;
static uint16_t s_seq;
static uint8_t s_outputs;
static int64_t s_outputs_off_at_us;

static void load_identity(void)
{
    nvs_handle_t handle;
    if (nvs_open("node", NVS_READONLY, &handle) == ESP_OK) {
        nvs_get_u8(handle, "id", &s_my_id);
        nvs_get_u8(handle, "channel", &s_channel);
        size_t len = sizeof(s_brain_mac);
        nvs_get_blob(handle, "brain", s_brain_mac, &len);
        nvs_close(handle);
    }
}

static void save_identity(void)
{
    nvs_handle_t handle;
    if (nvs_open("node", NVS_READWRITE, &handle) == ESP_OK) {
        nvs_set_u8(handle, "id", s_my_id);
        nvs_set_u8(handle, "channel", s_channel);
        nvs_set_blob(handle, "brain", s_brain_mac, sizeof(s_brain_mac));
        nvs_commit(handle);
        nvs_close(handle);
    }
}

static uint8_t read_inputs_raw(void)
{
    uint8_t value = 0;
    for (int i = 0; i < NODE_IO_COUNT; i++) {
        if (gpio_get_level(s_in_gpios[i]) == 0) {  /* dry contact to GND */
            value |= (1 << i);
        }
    }
    return value;
}

static void apply_outputs(uint8_t mask, uint32_t pulse_ms)
{
    s_outputs = mask;
    for (int i = 0; i < NODE_IO_COUNT; i++) {
        gpio_set_level(s_out_gpios[i], (mask & (1 << i)) ? 1 : 0);
    }
    if (mask == 0) {
        s_outputs_off_at_us = 0;
        return;
    }
    uint32_t effective_ms = pulse_ms;
    if (effective_ms == 0 ||
        effective_ms > CONFIG_PERIMETER_NODE_MAX_ON_MS) {
        effective_ms = CONFIG_PERIMETER_NODE_MAX_ON_MS;
    }
    s_outputs_off_at_us = esp_timer_get_time() +
                          (int64_t)effective_ms * 1000;
    ESP_LOGI(TAG, "Outputs 0x%02X, auto-off in %lu ms",
             mask, (unsigned long)effective_ms);
}

static void send_status(uint8_t type, uint8_t inputs)
{
    if (s_my_id == 0) {
        return;
    }
    perimeter_status_t status = {
        .battery_mv = 0,  /* mains-powered */
        .inputs = inputs,
        .outputs = s_outputs,
        .uptime_s = (uint32_t)(esp_timer_get_time() / 1000000),
    };
    perimeter_espnow_send(s_brain_mac, type, s_my_id, PERIMETER_BRAIN_ID,
                         s_seq++, &status, sizeof(status));
}

static bool wait_pair_ack(uint32_t timeout_ms, perimeter_rx_item_t *out)
{
    int64_t deadline = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
    while (esp_timer_get_time() < deadline) {
        if (xQueueReceive(s_rx_queue, out, pdMS_TO_TICKS(100)) == pdTRUE) {
            const perimeter_packet_t *pkt =
                (const perimeter_packet_t *)out->data;
            if (pkt->type == PERIMETER_MSG_PAIR_ACK) {
                return true;
            }
        }
    }
    return false;
}

static bool pair_with_brain(void)
{
    static const uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    perimeter_discovery_t disc = {
        .device_type = CONFIG_PERIMETER_NODE_TYPE,
        .fw_major = 3,
        .fw_minor = 0,
        .capabilities = 0,
    };
    for (uint8_t channel = 1; channel <= 13; channel++) {
        esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
        perimeter_espnow_send(broadcast, PERIMETER_MSG_DISCOVERY,
                             0, PERIMETER_BROADCAST_ID, s_seq++,
                             &disc, sizeof(disc));
        perimeter_rx_item_t item;
        if (wait_pair_ack(700, &item)) {
            const perimeter_packet_t *pkt =
                (const perimeter_packet_t *)item.data;
            if (pkt->payload_len < sizeof(perimeter_pair_ack_t)) {
                continue;
            }
            const perimeter_pair_ack_t *ack =
                (const perimeter_pair_ack_t *)pkt->payload;
            s_my_id = ack->assigned_id;
            s_channel = ack->channel;
            memcpy(s_brain_mac, item.mac, 6);
            save_identity();
            esp_wifi_set_channel(s_channel, WIFI_SECOND_CHAN_NONE);
            perimeter_espnow_add_peer(s_brain_mac, s_channel, true);
            ESP_LOGI(TAG, "Paired to the Brain: ID %u, channel %u, type %s",
                     s_my_id, s_channel,
                     perimeter_device_type_name(CONFIG_PERIMETER_NODE_TYPE));
            return true;
        }
    }
    ESP_LOGW(TAG, "Brain not found: is the pairing window open by button?");
    return false;
}

static void handle_packet(const perimeter_rx_item_t *item, uint8_t inputs)
{
    const perimeter_packet_t *pkt = (const perimeter_packet_t *)item->data;

    /* Accept commands only from the paired Brain, and only for ourselves. */
    if (memcmp(item->mac, s_brain_mac, 6) != 0) {
        return;
    }
    if (pkt->type == PERIMETER_MSG_COMMAND && pkt->dst_id == s_my_id &&
        pkt->payload_len >= sizeof(perimeter_command_t)) {
        const perimeter_command_t *cmd =
            (const perimeter_command_t *)pkt->payload;
        apply_outputs(cmd->output_mask, cmd->pulse_ms);

        perimeter_ack_t ack = {
            .acked_seq = pkt->seq,
            .result = 0,
        };
        perimeter_espnow_send(s_brain_mac, PERIMETER_MSG_ACK,
                             s_my_id, PERIMETER_BRAIN_ID, s_seq++,
                             &ack, sizeof(ack));
        send_status(PERIMETER_MSG_STATUS, inputs);
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== PERIMETER: Node (%s) ===",
             perimeter_device_type_name(CONFIG_PERIMETER_NODE_TYPE));

    uint64_t in_mask = 0;
    uint64_t out_mask = 0;
    for (int i = 0; i < NODE_IO_COUNT; i++) {
        in_mask |= (1ULL << s_in_gpios[i]);
        out_mask |= (1ULL << s_out_gpios[i]);
    }
    const gpio_config_t in_cfg = {
        .pin_bit_mask = in_mask | (1ULL << NODE_BIND_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&in_cfg));
    const gpio_config_t out_cfg = {
        .pin_bit_mask = out_mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out_cfg));
    apply_outputs(0, 0);  /* always start with outputs off */

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }
    load_identity();

    ESP_ERROR_CHECK(esp_netif_init());
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(err);
    }
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_channel(s_channel, WIFI_SECOND_CHAN_NONE);

    s_rx_queue = xQueueCreate(16, sizeof(perimeter_rx_item_t));
    ESP_ERROR_CHECK(perimeter_espnow_init(s_channel, s_rx_queue));
    if (s_my_id != 0) {
        perimeter_espnow_add_peer(s_brain_mac, s_channel, true);
    }

    uint8_t stable_inputs = read_inputs_raw();
    uint8_t candidate_inputs = stable_inputs;
    int candidate_count = 0;
    int64_t last_heartbeat_us = 0;
    int64_t bind_pressed_since = 0;

    if (s_my_id == 0) {
        ESP_LOGI(TAG, "Node is not paired: press PAIR on the Brain");
        pair_with_brain();
        send_status(PERIMETER_MSG_HEARTBEAT, stable_inputs);
    }

    while (true) {
        /* Commands from the queue, without blocking for long. */
        perimeter_rx_item_t item;
        while (xQueueReceive(s_rx_queue, &item, 0) == pdTRUE) {
            handle_packet(&item, stable_inputs);
        }

        /* Input debounce: the value must hold for 3 polls of 20 ms. */
        uint8_t raw = read_inputs_raw();
        if (raw == candidate_inputs) {
            if (candidate_count < 3) {
                candidate_count++;
            }
        } else {
            candidate_inputs = raw;
            candidate_count = 0;
        }
        if (candidate_count >= 3 && stable_inputs != candidate_inputs) {
            stable_inputs = candidate_inputs;
            ESP_LOGI(TAG, "Inputs changed: 0x%02X", stable_inputs);
            send_status(PERIMETER_MSG_STATUS, stable_inputs);
        }

        /* Output safety net. */
        if (s_outputs_off_at_us != 0 &&
            esp_timer_get_time() > s_outputs_off_at_us) {
            ESP_LOGW(TAG, "Outputs auto-off on the safety timer");
            apply_outputs(0, 0);
            send_status(PERIMETER_MSG_STATUS, stable_inputs);
        }

        /* Pairing button: hold for 3 seconds. */
        if (gpio_get_level(NODE_BIND_GPIO) == 0) {
            if (bind_pressed_since == 0) {
                bind_pressed_since = esp_timer_get_time();
            } else if (esp_timer_get_time() - bind_pressed_since > 3000000) {
                bind_pressed_since = 0;
                pair_with_brain();
                send_status(PERIMETER_MSG_HEARTBEAT, stable_inputs);
            }
        } else {
            bind_pressed_since = 0;
        }

        if (esp_timer_get_time() - last_heartbeat_us > 60000000) {
            last_heartbeat_us = esp_timer_get_time();
            send_status(PERIMETER_MSG_HEARTBEAT, stable_inputs);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
