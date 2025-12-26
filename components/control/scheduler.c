/**
 * @file scheduler.c
 * @brief Task scheduler for pump and light control
 */

#include "scheduler.h"
#include "control.h"
#include "motor.h"
#include "relay.h"
#include "config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <time.h>
#include <sys/time.h>

static const char *TAG = "SCHEDULER";
static uint32_t last_pump_run_time = 0;
static bool scheduler_enabled = true;

esp_err_t scheduler_init(void)
{
    last_pump_run_time = 0;
    scheduler_enabled = true;
    ESP_LOGI(TAG, "Scheduler initialized");
    return ESP_OK;
}

esp_err_t scheduler_update(sensor_data_t *sensors)
{
    if (!scheduler_enabled || sensors == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint32_t current_time = xTaskGetTickCount() / portTICK_PERIOD_MS;

    // Pump scheduling: run pump periodically if water level is OK
    if (sensors->water_level >= WATER_LEVEL_MIN && 
        sensors->water_level < WATER_LEVEL_MAX) {
        
        uint32_t time_since_last_run = current_time - last_pump_run_time;
        
        // Check if it's time to run the pump
        if (time_since_last_run >= PUMP_IDLE_TIME_MS) {
            ESP_LOGI(TAG, "Scheduler: Starting pump (water level: %.2f cm)", sensors->water_level);
            motor_start(PUMP_RUN_TIME_MS);
            last_pump_run_time = current_time;
        }
    } else {
        // Water level out of range - don't schedule pump
        motor_stop();
    }

    // Light scheduling: time-based control
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm timeinfo;
    localtime_r(&tv.tv_sec, &timeinfo);
    
    int current_hour = timeinfo.tm_hour;
    bool should_be_on = (current_hour >= LIGHT_ON_HOUR && current_hour < LIGHT_OFF_HOUR);
    
    bool light_current_state;
    relay_get(RELAY_LIGHT, &light_current_state);
    
    if (should_be_on != light_current_state) {
        relay_set(RELAY_LIGHT, should_be_on);
        ESP_LOGI(TAG, "Scheduler: Light %s (hour: %d)", should_be_on ? "ON" : "OFF", current_hour);
    }

    // Air pump: keep running (or schedule based on needs)
    // For now, keep it on if water level is OK
    bool air_pump_state;
    relay_get(RELAY_AIR, &air_pump_state);
    bool should_air_be_on = (sensors->water_level >= WATER_LEVEL_MIN);
    
    if (should_air_be_on != air_pump_state) {
        relay_set(RELAY_AIR, should_air_be_on);
    }

    return ESP_OK;
}

void scheduler_enable(bool enable)
{
    scheduler_enabled = enable;
    ESP_LOGI(TAG, "Scheduler %s", enable ? "enabled" : "disabled");
}

bool scheduler_is_enabled(void)
{
    return scheduler_enabled;
}

