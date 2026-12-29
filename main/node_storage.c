#include "node_storage.h"
#include "esp_log.h"
#include "nvs.h"

static const char *TAG = "storage";

static uint32_t boot_count = 0;

void node_storage_load_boot_count(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("node", NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_get_u32(handle, "boot_count", &boot_count);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        boot_count = 0;
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error reading boot count from NVS: %s", esp_err_to_name(err));
        nvs_close(handle);
        return;
    }

    boot_count++;
    err = nvs_set_u32(handle, "boot_count", boot_count);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error writing boot count to NVS: %s", esp_err_to_name(err));
    }

    err = nvs_commit(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error committing NVS changes: %s", esp_err_to_name(err));
    }

    nvs_close(handle);

    ESP_LOGI(TAG, "Boot count: %lu", (unsigned long)boot_count);
}

uint32_t node_storage_get_boot_count(void)
{
    return boot_count;
}