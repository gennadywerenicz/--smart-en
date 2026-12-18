#include "registry.h"

#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "registry";
static brain_node_t s_nodes[PERIMETER_MAX_NODES];
static int s_count;

/* Only the permanent part goes into NVS: MAC, ID, type.
 * last_seen and the inputs would be stale after a reboot anyway. */
typedef struct {
    uint8_t mac[6];
    uint8_t id;
    uint8_t device_type;
} stored_node_t;

esp_err_t registry_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        return err;
    }

    nvs_handle_t handle;
    if (nvs_open("perimeter", NVS_READONLY, &handle) != ESP_OK) {
        s_count = 0;
        return ESP_OK;  /* first run: no registry yet */
    }
    stored_node_t stored[PERIMETER_MAX_NODES];
    size_t size = sizeof(stored);
    if (nvs_get_blob(handle, "nodes", stored, &size) == ESP_OK) {
        s_count = (int)(size / sizeof(stored_node_t));
        if (s_count > PERIMETER_MAX_NODES) {
            s_count = PERIMETER_MAX_NODES;
        }
        for (int i = 0; i < s_count; i++) {
            memset(&s_nodes[i], 0, sizeof(s_nodes[i]));
            memcpy(s_nodes[i].mac, stored[i].mac, 6);
            s_nodes[i].id = stored[i].id;
            s_nodes[i].device_type = stored[i].device_type;
            s_nodes[i].active = true;
            s_nodes[i].last_seen_us = esp_timer_get_time();
        }
    }
    nvs_close(handle);
    ESP_LOGI(TAG, "Units loaded from NVS: %d", s_count);
    return ESP_OK;
}

esp_err_t registry_save(void)
{
    stored_node_t stored[PERIMETER_MAX_NODES];
    for (int i = 0; i < s_count; i++) {
        memcpy(stored[i].mac, s_nodes[i].mac, 6);
        stored[i].id = s_nodes[i].id;
        stored[i].device_type = s_nodes[i].device_type;
    }
    nvs_handle_t handle;
    esp_err_t err = nvs_open("perimeter", NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_blob(handle, "nodes", stored,
                       s_count * sizeof(stored_node_t));
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return err;
}

int registry_count(void)
{
    return s_count;
}

brain_node_t *registry_get(int index)
{
    return (index >= 0 && index < s_count) ? &s_nodes[index] : NULL;
}

brain_node_t *registry_find_by_mac(const uint8_t mac[6])
{
    for (int i = 0; i < s_count; i++) {
        if (memcmp(s_nodes[i].mac, mac, 6) == 0) {
            return &s_nodes[i];
        }
    }
    return NULL;
}

brain_node_t *registry_find_by_id(uint8_t id)
{
    for (int i = 0; i < s_count; i++) {
        if (s_nodes[i].id == id) {
            return &s_nodes[i];
        }
    }
    return NULL;
}

brain_node_t *registry_first_of_type(uint8_t device_type)
{
    for (int i = 0; i < s_count; i++) {
        if (s_nodes[i].device_type == device_type) {
            return &s_nodes[i];
        }
    }
    return NULL;
}

brain_node_t *registry_add(const uint8_t mac[6], uint8_t device_type)
{
    brain_node_t *existing = registry_find_by_mac(mac);
    if (existing != NULL) {
        return existing;
    }
    if (s_count >= PERIMETER_MAX_NODES) {
        return NULL;
    }
    brain_node_t *node = &s_nodes[s_count];
    memset(node, 0, sizeof(*node));
    memcpy(node->mac, mac, 6);
    node->id = (uint8_t)(s_count + 1);
    node->device_type = device_type;
    node->active = true;
    node->last_seen_us = esp_timer_get_time();
    s_count++;
    registry_save();
    return node;
}

void registry_touch(brain_node_t *node)
{
    if (node != NULL) {
        node->last_seen_us = esp_timer_get_time();
        node->lost_notified = false;
    }
}
