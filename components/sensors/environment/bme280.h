/**
 * @file bme280.h
 * @brief BME280 environment sensor driver (temperature + humidity + pressure)
 */

#ifndef BME280_H
#define BME280_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float temperature;  // Air temperature in Celsius
    float humidity;     // Relative humidity in %
    float pressure;     // Atmospheric pressure in hPa
    bool valid;         // True if reading is valid
} bme280_reading_t;

/**
 * @brief Initialize BME280 sensor
 * @param i2c_num I2C port number
 * @param i2c_addr I2C device address (typically 0x76 or 0x77)
 * @return ESP_OK on success
 */
esp_err_t bme280_init(i2c_port_t i2c_num, uint8_t i2c_addr);

/**
 * @brief Read all sensor values
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t bme280_read(bme280_reading_t *reading);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t bme280_get_reading(bme280_reading_t *reading);

#endif // BME280_H

