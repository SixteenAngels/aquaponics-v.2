/**
 * @file ds18b20.h
 * @brief DS18B20 temperature sensor driver
 */

#ifndef DS18B20_H
#define DS18B20_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float temperature;  // Temperature in Celsius
    bool valid;         // True if reading is valid
} ds18b20_reading_t;

/**
 * @brief Initialize DS18B20 sensor
 * @param gpio_pin GPIO pin for OneWire bus
 * @return ESP_OK on success
 */
esp_err_t ds18b20_init(gpio_num_t gpio_pin);

/**
 * @brief Read temperature from DS18B20
 * @param temperature Pointer to store temperature value
 * @return ESP_OK on success
 */
esp_err_t ds18b20_read_temperature(float *temperature);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t ds18b20_get_reading(ds18b20_reading_t *reading);

#endif // DS18B20_H

