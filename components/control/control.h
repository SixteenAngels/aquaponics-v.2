/**
 * @file control.h
 * @brief Control system header
 */

#ifndef CONTROL_H
#define CONTROL_H

#include "esp_err.h"
#include <stdbool.h>

// Sensor data structure
typedef struct {
    float water_temp;      // Water temperature (Celsius)
    float ph;              // pH value
    float tds;             // TDS (ppm)
    float turbidity;       // Turbidity (NTU)
    float do_mg_l;         // Dissolved Oxygen (mg/L)
    float do_percent;      // Dissolved Oxygen (% saturation)
    float ec;              // Electrical Conductivity (µS/cm)
    float water_level;     // Water level (cm)
    float air_temp;        // Air temperature (Celsius)
    float air_humidity;    // Air humidity (%)
    bool sensors_valid;    // True if all sensors are valid
    uint32_t timestamp;    // Timestamp of reading
} sensor_data_t;

// System state
typedef struct {
    sensor_data_t sensors;
    bool pump_running;
    bool air_pump_on;
    bool light_on;
    bool heater_on;
    bool failsafe_active;
    uint32_t uptime_seconds;
} system_state_t;

/**
 * @brief Initialize control system
 * @return ESP_OK on success
 */
esp_err_t control_init(void);

/**
 * @brief Get current system state
 * @param state Pointer to state structure
 * @return ESP_OK on success
 */
esp_err_t control_get_state(system_state_t *state);

/**
 * @brief Get water level (for motor safety check)
 * @return Water level in cm
 */
float get_water_level(void);

/**
 * @brief Update sensor data
 * @param data Sensor data structure
 * @return ESP_OK on success
 */
esp_err_t control_update_sensors(sensor_data_t *data);

#endif // CONTROL_H

