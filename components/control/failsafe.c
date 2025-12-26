/**
 * @file failsafe.c
 * @brief Failsafe and safety system
 */

#include "failsafe.h"
#include "control.h"
#include "relay.h"
#include "motor.h"
#include "buzzer.h"
#include "config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "FAILSAFE";
static bool failsafe_active = false;
static uint32_t last_sensor_update = 0;

esp_err_t failsafe_init(void)
{
    failsafe_active = false;
    last_sensor_update = 0;
    
    // Boot default: all relays OFF
    relay_all_off();
    
    ESP_LOGI(TAG, "Failsafe system initialized");
    return ESP_OK;
}

esp_err_t failsafe_check(sensor_data_t *sensors)
{
    if (sensors == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t current_time = xTaskGetTickCount() / portTICK_PERIOD_MS;

    // Check 1: Sensor timeout
    if (current_time - last_sensor_update > SENSOR_TIMEOUT_MS) {
        if (!failsafe_active) {
            ESP_LOGE(TAG, "FAILSAFE: Sensor timeout detected");
            failsafe_activate();
        }
        return ESP_ERR_TIMEOUT;
    }

    // Check 2: Low water level (critical)
    if (sensors->water_level < WATER_LEVEL_MIN) {
        if (!failsafe_active) {
            ESP_LOGE(TAG, "FAILSAFE: Critical low water level: %.2f cm", sensors->water_level);
            failsafe_activate();
        }
        motor_stop();
        buzzer_start();
        return ESP_ERR_INVALID_STATE;
    }

    // Check 3: Invalid sensor readings
    if (!sensors->sensors_valid) {
        ESP_LOGW(TAG, "FAILSAFE: Invalid sensor readings detected");
        // Don't activate full failsafe, but be cautious
        motor_stop();
    }

    // If we get here and failsafe was active, we can deactivate
    if (failsafe_active && sensors->sensors_valid && 
        sensors->water_level >= WATER_LEVEL_MIN) {
        failsafe_deactivate();
    }

    last_sensor_update = current_time;
    return ESP_OK;
}

void failsafe_activate(void)
{
    if (failsafe_active) {
        return; // Already active
    }

    ESP_LOGE(TAG, "FAILSAFE ACTIVATED - Entering safe mode");
    
    failsafe_active = true;
    
    // Turn off all actuators
    motor_stop();
    relay_all_off();
    
    // Alert
    buzzer_alert();
    buzzer_start(); // Keep buzzing
    
    // Log critical state
    ESP_LOGE(TAG, "System in failsafe mode - manual intervention required");
}

void failsafe_deactivate(void)
{
    if (!failsafe_active) {
        return;
    }

    ESP_LOGI(TAG, "FAILSAFE DEACTIVATED - Resuming normal operation");
    
    failsafe_active = false;
    buzzer_stop();
}

bool failsafe_is_active(void)
{
    return failsafe_active;
}

void failsafe_update_sensor_timestamp(void)
{
    last_sensor_update = xTaskGetTickCount() / portTICK_PERIOD_MS;
}

