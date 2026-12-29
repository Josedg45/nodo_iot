#include "node_time.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"

static const char *TAG = "time";

void node_time_init(void)
{
    ESP_LOGI(TAG, "Starting time sync");
    esp_sntp_config_t sntp_cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    sntp_cfg.start = false;
    ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp_cfg));
}

void node_time_start(void)
{
    ESP_LOGI(TAG, "Starting SNTP service");
    esp_netif_sntp_start();
}