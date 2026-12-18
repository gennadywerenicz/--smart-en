/*
 * PERIMETER: Eye (ESP32-S3 + trail camera).
 *
 * The Eye sleeps almost all the time. It wakes on PIR, tamper, or every 6 hours,
 * reports to the Brain, and on a trigger photographs with its own
 * OV2640/OV5640 camera straight into PSRAM and sends the JPEG in chunks, re-requesting
 * the lost ones, then sleeps again. There is no SD card and no third-party trail camera:
 * somebody else's trail camera cannot write into our PSRAM, and sharing its SD was
 * the project's main risk.
 *
 * Why an S3 and not a C3: PSRAM for the camera frame buffer, the sensor's DVP interface
 * and USB for debugging. You pay in active-mode consumption
 * and module price; in deep sleep the board decides, not the chip.
 */

#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "perimeter_espnow.h"
#include "camera_photo.h"
#include "sdkconfig.h"

static const char *TAG = "eye";

static QueueHandle_t s_rx_queue;
static uint8_t s_my_id;
static uint8_t s_brain_mac[6];
static uint8_t s_channel = CONFIG_PERIMETER_CHANNEL;
static uint16_t s_seq;

static void load_identity(void)
{
    nvs_handle_t handle;
    if (nvs_open("eye", NVS_READONLY, &handle) == ESP_OK) {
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
    if (nvs_open("eye", NVS_READWRITE, &handle) == ESP_OK) {
        nvs_set_u8(handle, "id", s_my_id);
        nvs_set_u8(handle, "channel", s_channel);
        nvs_set_blob(handle, "brain", s_brain_mac, sizeof(s_brain_mac));
        nvs_commit(handle);
        nvs_close(handle);
    }
}

static uint16_t read_battery_mv(void)
{
    /* 1:2 divider on GPIO1: battery voltage = measured * 2.
     * Without calibration this is an estimate, not an accurate voltmeter. */
    adc_oneshot_unit_handle_t adc = NULL;
    const adc_oneshot_unit_init_cfg_t unit_cfg = {.unit_id = ADC_UNIT_1};
    if (adc_oneshot_new_unit(&unit_cfg, &adc) != ESP_OK) {
        return 0;
    }
    const adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    adc_oneshot_config_channel(adc, EYE_BATTERY_ADC_CHANNEL, &chan_cfg);
    int raw = 0;
    adc_oneshot_read(adc, EYE_BATTERY_ADC_CHANNEL, &raw);
    adc_oneshot_del_unit(adc);
    return (uint16_t)(raw * 3300 / 4095 * 2);
}

static esp_err_t wifi_sta_init(uint8_t channel)
{
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&init_cfg);
    if (err != ESP_OK) {
        return err;
    }
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    err = esp_wifi_start();
    if (err != ESP_OK) {
        return err;
    }
    /* ESP-NOW lives on the Wi-Fi channel. The Eye does not connect to the router,
     * it simply sits on the Brain's channel, learned during pairing. */
    return esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

static void send_status(uint8_t type)
{
    perimeter_status_t status = {
        .battery_mv = read_battery_mv(),
        .inputs = 0,
        .outputs = 0,
        .uptime_s = (uint32_t)(esp_timer_get_time() / 1000000),
    };
    perimeter_espnow_send(s_brain_mac, type, s_my_id, PERIMETER_BRAIN_ID,
                         s_seq++, &status, sizeof(status));
}

/* Wait for a packet of the needed type for at most timeout_ms. */
static bool wait_packet(uint8_t type, uint32_t timeout_ms,
                        perimeter_rx_item_t *out)
{
    int64_t deadline = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
    while (esp_timer_get_time() < deadline) {
        TickType_t wait = pdMS_TO_TICKS(100);
        if (xQueueReceive(s_rx_queue, out, wait) == pdTRUE) {
            const perimeter_packet_t *pkt =
                (const perimeter_packet_t *)out->data;
            if (pkt->type == type) {
                return true;
            }
        }
    }
    return false;
}

/* Pairing: scan channels 1..13, shouting DISCOVERY on each.
 * The Brain answers only if its pairing window is open by button. */
static bool pair_with_brain(void)
{
    static const uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    perimeter_discovery_t disc = {
        .device_type = PERIMETER_DEV_EYE,
        .fw_major = 3,
        .fw_minor = 0,
        .capabilities = 1,  /* can do photos */
    };

    for (uint8_t channel = 1; channel <= 13; channel++) {
        esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
        /* The broadcast peer is recreated for the channel in the transport at init;
         * here we just send: a peer with channel 0 uses the current channel. */
        perimeter_espnow_send(broadcast, PERIMETER_MSG_DISCOVERY,
                             0, PERIMETER_BROADCAST_ID, s_seq++,
                             &disc, sizeof(disc));
        perimeter_rx_item_t item;
        if (wait_packet(PERIMETER_MSG_PAIR_ACK, 700, &item)) {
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
            ESP_LOGI(TAG, "Paired to the Brain: my ID %u, channel %u",
                     s_my_id, s_channel);
            return true;
        }
    }
    ESP_LOGW(TAG, "Brain not found: is the pairing window open by button?");
    return false;
}

/* Sending a photo in windows, re-requesting lost chunks. */
static void send_photo(const uint8_t *jpeg, size_t len)
{
    uint16_t total_chunks =
        (uint16_t)((len + PERIMETER_PHOTO_CHUNK - 1) / PERIMETER_PHOTO_CHUNK);
    uint16_t photo_id = (uint16_t)(esp_timer_get_time() / 1000);

    perimeter_photo_begin_t begin = {
        .photo_id = photo_id,
        .total_size = (uint32_t)len,
        .total_chunks = total_chunks,
        .chunk_size = PERIMETER_PHOTO_CHUNK,
        .crc32 = perimeter_crc32(jpeg, len),
    };
    perimeter_espnow_send(s_brain_mac, PERIMETER_MSG_PHOTO_BEGIN,
                         s_my_id, PERIMETER_BRAIN_ID, s_seq++,
                         &begin, sizeof(begin));
    vTaskDelay(pdMS_TO_TICKS(50));

    /* List of chunks to send: first all of them, then only the lost ones. */
    bool *to_send = malloc(total_chunks);
    if (to_send == NULL) {
        return;
    }
    memset(to_send, 1, total_chunks);

    for (int round = 0; round < EYE_PHOTO_MAX_ROUNDS; round++) {
        int sent_in_window = 0;
        for (uint16_t i = 0; i < total_chunks; i++) {
            if (!to_send[i]) {
                continue;
            }
            perimeter_photo_chunk_t chunk = {
                .photo_id = photo_id,
                .chunk_index = i,
            };
            size_t offset = (size_t)i * PERIMETER_PHOTO_CHUNK;
            size_t chunk_len = len - offset;
            if (chunk_len > PERIMETER_PHOTO_CHUNK) {
                chunk_len = PERIMETER_PHOTO_CHUNK;
            }
            memcpy(chunk.data, jpeg + offset, chunk_len);
            perimeter_espnow_send(s_brain_mac, PERIMETER_MSG_PHOTO_CHUNK,
                                 s_my_id, PERIMETER_BRAIN_ID, s_seq++,
                                 &chunk, (uint16_t)(4 + chunk_len));
            /* Pause between chunks: without it ESP-NOW chokes
             * and losses grow instead of falling. */
            vTaskDelay(pdMS_TO_TICKS(5));
            if (++sent_in_window >= EYE_PHOTO_WINDOW) {
                sent_in_window = 0;
                vTaskDelay(pdMS_TO_TICKS(30));
            }
        }

        perimeter_photo_end_t end = {
            .photo_id = photo_id,
            .received_chunks = 0,
            .total_chunks = total_chunks,
        };
        perimeter_espnow_send(s_brain_mac, PERIMETER_MSG_PHOTO_END,
                             s_my_id, PERIMETER_BRAIN_ID, s_seq++,
                             &end, sizeof(end));

        perimeter_rx_item_t item;
        if (wait_packet(PERIMETER_MSG_PHOTO_DONE, 3000, &item)) {
            ESP_LOGI(TAG, "Brain received the whole photo");
            break;
        }
        /* Look for a NACK in the queue a little longer. */
        bool got_nack = false;
        int64_t deadline = esp_timer_get_time() + 2000000;
        while (esp_timer_get_time() < deadline) {
            if (xQueueReceive(s_rx_queue, &item, pdMS_TO_TICKS(100)) != pdTRUE) {
                continue;
            }
            const perimeter_packet_t *pkt =
                (const perimeter_packet_t *)item.data;
            if (pkt->type == PERIMETER_MSG_PHOTO_DONE) {
                got_nack = false;
                round = EYE_PHOTO_MAX_ROUNDS;
                break;
            }
            if (pkt->type == PERIMETER_MSG_PHOTO_NACK &&
                pkt->payload_len >= sizeof(perimeter_photo_nack_t)) {
                const perimeter_photo_nack_t *nack =
                    (const perimeter_photo_nack_t *)pkt->payload;
                memset(to_send, 0, total_chunks);
                int listed = nack->missing_count < PERIMETER_NACK_MAX
                                 ? nack->missing_count
                                 : PERIMETER_NACK_MAX;
                for (int i = 0; i < listed; i++) {
                    if (nack->missing[i] < total_chunks) {
                        to_send[nack->missing[i]] = true;
                    }
                }
                ESP_LOGI(TAG, "Re-sending %d lost chunks, round %d",
                         listed, round + 1);
                got_nack = true;
                break;
            }
        }
        if (!got_nack) {
            break;
        }
    }
    free(to_send);
}

static void go_to_sleep(void)
{
    ESP_LOGI(TAG, "Deep sleep: PIR, tamper, or %d hours",
             EYE_HEARTBEAT_S / 3600);
    gpio_set_level(EYE_LED_GPIO, 0);

    /* ext1: several RTC pins, one polarity - high level.
     * In the original example ext1 was enabled but EXT0 was checked,
     * so the trigger never fired. */
    rtc_gpio_pulldown_en(EYE_PIR_GPIO);
    rtc_gpio_pulldown_en(EYE_TAMPER_GPIO);
    esp_sleep_enable_ext1_wakeup_io(
        (1ULL << EYE_PIR_GPIO) | (1ULL << EYE_TAMPER_GPIO),
        ESP_EXT1_WAKEUP_ANY_HIGH);
    esp_sleep_enable_timer_wakeup((uint64_t)EYE_HEARTBEAT_S * 1000000ULL);
    esp_deep_sleep_start();
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== PERIMETER: Eye ===");

    const gpio_config_t out_cfg = {
        .pin_bit_mask = (1ULL << EYE_LED_GPIO) |
                        (1ULL << EYE_IR_LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out_cfg));
    gpio_set_level(EYE_LED_GPIO, 1);
    gpio_set_level(EYE_IR_LED_GPIO, 0);       /* IR illumination off */

    const gpio_config_t in_cfg = {
        .pin_bit_mask = (1ULL << EYE_PIR_GPIO) |
                        (1ULL << EYE_TAMPER_GPIO) |
                        (1ULL << EYE_BIND_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&in_cfg));
    /* Pairing button to GND: it needs a pull-up, not a pull-down. */
    gpio_set_pull_mode(EYE_BIND_GPIO, GPIO_PULLUP_ONLY);

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }
    load_identity();

    ESP_ERROR_CHECK(wifi_sta_init(s_channel));
    s_rx_queue = xQueueCreate(16, sizeof(perimeter_rx_item_t));
    ESP_ERROR_CHECK(perimeter_espnow_init(s_channel, s_rx_queue));
    if (s_my_id != 0) {
        perimeter_espnow_add_peer(s_brain_mac, s_channel, true);
    }

    /* Pairing: button held at startup, or the unit is not paired yet. */
    if (gpio_get_level(EYE_BIND_GPIO) == 0 || s_my_id == 0) {
        ESP_LOGI(TAG, "Pairing mode: press PAIR on the Brain");
        if (pair_with_brain()) {
            esp_wifi_set_channel(s_channel, WIFI_SECOND_CHAN_NONE);
            perimeter_espnow_add_peer(s_brain_mac, s_channel, true);
            send_status(PERIMETER_MSG_HEARTBEAT);
        }
        go_to_sleep();
    }

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    uint64_t wake_pins = esp_sleep_get_ext1_wakeup_status();
    bool tamper = (cause == ESP_SLEEP_WAKEUP_EXT1) &&
                  (wake_pins & (1ULL << EYE_TAMPER_GPIO));
    bool pir = (cause == ESP_SLEEP_WAKEUP_EXT1) &&
               (wake_pins & (1ULL << EYE_PIR_GPIO));

    if (tamper) {
        ESP_LOGE(TAG, "Cover TAMPER");
        send_status(PERIMETER_MSG_TAMPER);
    } else if (pir) {
        ESP_LOGW(TAG, "Motion from PIR");
        send_status(PERIMETER_MSG_TRIGGER);
    } else {
        ESP_LOGI(TAG, "Scheduled heartbeat");
        send_status(PERIMETER_MSG_HEARTBEAT);
        go_to_sleep();
    }

    /* Trigger/tamper: report to the Brain first, then the photo.
     * The siren must not wait while the sensor warms up. */
    vTaskDelay(pdMS_TO_TICKS(200));
    const uint8_t *jpeg = NULL;
    size_t jpeg_len = 0;
    err = camera_photo_capture(&jpeg, &jpeg_len);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Photo in PSRAM: %u bytes, sending to the Brain in chunks",
                 (unsigned)jpeg_len);
        send_photo(jpeg, jpeg_len);
        camera_photo_release();
    } else {
        ESP_LOGW(TAG, "Could not get a photo: %s", esp_err_to_name(err));
    }

    go_to_sleep();
}
