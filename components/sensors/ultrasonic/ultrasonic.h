/**
 * @file ultrasonic.h
 * @brief Ultrasonic water level sensor driver (JSN-SR04T)
 */

#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include "esp_err.h"
#include "driver/gpio.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float distance_cm;  // Distance in centimeters
    float water_level_cm; // Water level (calculated from distance)
    bool valid;          // True if reading is valid
} ultrasonic_reading_t;

/**
 * @brief Initialize ultrasonic sensor
 * @param trig_pin GPIO pin for trigger
 * @param echo_pin GPIO pin for echo
 * @param max_distance_cm Maximum measurable distance in cm
 * @return ESP_OK on success
 */
esp_err_t ultrasonic_init(gpio_num_t trig_pin, gpio_num_t echo_pin, float max_distance_cm);

/**
 * @brief Read distance from ultrasonic sensor
 * @param distance_cm Pointer to store distance in cm
 * @return ESP_OK on success
 */
esp_err_t ultrasonic_read_distance(float *distance_cm);

/**
 * @brief Calculate water level from distance
 * @param sensor_height_cm Height of sensor above tank bottom (cm)
 * @param distance_cm Measured distance from sensor
 * @param water_level_cm Pointer to store calculated water level
 * @return ESP_OK on success
 */
esp_err_t ultrasonic_calculate_water_level(float sensor_height_cm, float distance_cm, float *water_level_cm);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t ultrasonic_get_reading(ultrasonic_reading_t *reading);

/**
 * @brief Set sensor height for water level calculation
 * @param sensor_height_cm Height of sensor above tank bottom
 */
void ultrasonic_set_sensor_height(float sensor_height_cm);

#endif // ULTRASONIC_H

