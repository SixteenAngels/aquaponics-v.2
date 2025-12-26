/**
 * @file buzzer.c
 * @brief Buzzer control implementation
 */

#include "buzzer.h"
#include "pinmap.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"

static const char *TAG = "BUZZER";
static bool buzzer_active = false;
static TimerHandle_t buzzer_timer = NULL;

static void buzzer_timer_callback(TimerHandle_t xTimer)
{
    gpio_set_level(BUZZER_PIN, 0);
    buzzer_active = false;
    ESP_LOGI(TAG, "Buzzer stopped");
}

esp_err_t buzzer_init(void)
{
    buzzer_active = false;
    gpio_set_level(BUZZER_PIN, 0);

    // Create timer for auto-stop
    buzzer_timer = xTimerCreate(
        "buzzer_timer",
        pdMS_TO_TICKS(1000),
        pdFALSE,
        NULL,
        buzzer_timer_callback
    );

    if (buzzer_timer == NULL) {
        ESP_LOGE(TAG, "Failed to create buzzer timer");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Buzzer initialized");
    return ESP_OK;
}

esp_err_t buzzer_beep(uint32_t duration_ms, uint32_t frequency_hz)
{
    (void)frequency_hz; // Simple buzzer - frequency not implemented

    // Stop any existing beep
    buzzer_stop();

    // Start buzzer
    gpio_set_level(BUZZER_PIN, 1);
    buzzer_active = true;

    // Set timer to stop
    if (duration_ms > 0) {
        xTimerChangePeriod(buzzer_timer, pdMS_TO_TICKS(duration_ms), 0);
        xTimerStart(buzzer_timer, 0);
    }

    ESP_LOGI(TAG, "Buzzer beep: %lu ms", duration_ms);
    return ESP_OK;
}

esp_err_t buzzer_start(void)
{
    gpio_set_level(BUZZER_PIN, 1);
    buzzer_active = true;
    ESP_LOGI(TAG, "Buzzer started (continuous)");
    return ESP_OK;
}

esp_err_t buzzer_stop(void)
{
    if (buzzer_timer != NULL) {
        xTimerStop(buzzer_timer, 0);
    }

    gpio_set_level(BUZZER_PIN, 0);
    buzzer_active = false;
    return ESP_OK;
}

esp_err_t buzzer_alert(void)
{
    // Pattern: beep-beep-beep
    for (int i = 0; i < 3; i++) {
        buzzer_beep(200, 0);
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    return ESP_OK;
}

