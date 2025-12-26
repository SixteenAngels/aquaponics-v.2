/**
 * @file watchdog.c
 * @brief Watchdog timer
 */

#include "watchdog.h"
#include "config.h"
#include "esp_log.h"
#include "esp_task_wdt.h"

static const char *TAG = "WATCHDOG";

esp_err_t watchdog_init(void)
{
    ESP_LOGI(TAG, "Initializing watchdog (timeout: %d s)", WATCHDOG_TIMEOUT_S);
    
    esp_err_t ret = esp_task_wdt_init(WATCHDOG_TIMEOUT_S, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize watchdog");
        return ret;
    }

    // Add current task to watchdog
    ret = esp_task_wdt_add(NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add task to watchdog");
        return ret;
    }

    ESP_LOGI(TAG, "Watchdog initialized");
    return ESP_OK;
}

esp_err_t watchdog_feed(void)
{
    return esp_task_wdt_reset();
}

