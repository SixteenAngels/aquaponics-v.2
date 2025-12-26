/**
 * @file control.c
 * @brief Control system implementation
 */

#include "control.h"
#include "motor.h"
#include "relay.h"
#include "failsafe.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "CONTROL";
static system_state_t system_state = {0};
static float current_water_level = 0.0f;

esp_err_t control_init(void)
{
    memset(&system_state, 0, sizeof(system_state_t));
    current_water_level = 0.0f;
    ESP_LOGI(TAG, "Control system initialized");
    return ESP_OK;
}

esp_err_t control_get_state(system_state_t *state)
{
    if (state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Update actuator states
    motor_get_state(&state->pump_running);
    relay_get(RELAY_AIR, &state->air_pump_on);
    relay_get(RELAY_LIGHT, &state->light_on);
    relay_get(RELAY_HEATER, &state->heater_on);

    // Copy sensor data
    state->sensors = system_state.sensors;
    
    // Update failsafe status
    state->failsafe_active = failsafe_is_active();
    
    // Update uptime
    state->uptime_seconds = esp_timer_get_time() / 1000000;

    return ESP_OK;
}

float get_water_level(void)
{
    return current_water_level;
}

esp_err_t control_update_sensors(sensor_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    system_state.sensors = *data;
    current_water_level = data->water_level;
    
    return ESP_OK;
}

