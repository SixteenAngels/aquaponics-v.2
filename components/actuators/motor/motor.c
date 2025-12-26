/**
 * @file motor.c
 * @brief Motor (water pump) control implementation
 */

#include "motor.h"
#include "relay.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"

static const char *TAG = "MOTOR";
static bool motor_running = false;
static TimerHandle_t motor_timer = NULL;
static float min_water_level = 10.0f; // Minimum water level to allow motor operation

// External function to get water level (implemented in control module)
extern float get_water_level(void);

static void motor_timer_callback(TimerHandle_t xTimer)
{
    ESP_LOGI(TAG, "Motor timer expired - stopping motor");
    motor_stop();
}

esp_err_t motor_init(void)
{
    motor_running = false;
    
    // Create timer for auto-stop functionality
    motor_timer = xTimerCreate(
        "motor_timer",
        pdMS_TO_TICKS(30000), // Default 30 seconds
        pdFALSE,              // One-shot
        NULL,
        motor_timer_callback
    );

    if (motor_timer == NULL) {
        ESP_LOGE(TAG, "Failed to create motor timer");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Motor control initialized");
    return ESP_OK;
}

bool motor_can_run(void)
{
    float water_level = get_water_level();
    
    // Safety check: don't run motor if water level is too low
    if (water_level < min_water_level) {
        ESP_LOGW(TAG, "Motor cannot run: water level too low (%.2f cm < %.2f cm)", 
                 water_level, min_water_level);
        return false;
    }

    return true;
}

esp_err_t motor_start(uint32_t duration_ms)
{
    // Safety check
    if (!motor_can_run()) {
        ESP_LOGW(TAG, "Motor start denied: safety check failed");
        return ESP_ERR_INVALID_STATE;
    }

    if (motor_running) {
        ESP_LOGW(TAG, "Motor already running");
        return ESP_OK;
    }

    // Start motor via relay
    esp_err_t ret = relay_set(RELAY_PUMP, true);
    if (ret != ESP_OK) {
        return ret;
    }

    motor_running = true;

    // Start timer if duration specified
    if (duration_ms > 0) {
        xTimerChangePeriod(motor_timer, pdMS_TO_TICKS(duration_ms), 0);
        xTimerStart(motor_timer, 0);
        ESP_LOGI(TAG, "Motor started for %lu ms", duration_ms);
    } else {
        ESP_LOGI(TAG, "Motor started (continuous)");
    }

    return ESP_OK;
}

esp_err_t motor_stop(void)
{
    if (!motor_running) {
        return ESP_OK;
    }

    // Stop timer
    if (motor_timer != NULL) {
        xTimerStop(motor_timer, 0);
    }

    // Stop motor via relay
    esp_err_t ret = relay_set(RELAY_PUMP, false);
    if (ret != ESP_OK) {
        return ret;
    }

    motor_running = false;
    ESP_LOGI(TAG, "Motor stopped");

    return ESP_OK;
}

esp_err_t motor_get_state(bool *is_running)
{
    if (is_running == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    *is_running = motor_running;
    return ESP_OK;
}

