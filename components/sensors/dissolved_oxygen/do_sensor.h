/**
 * @file do_sensor.h
 * @brief Dissolved Oxygen (DO) sensor driver
 */

#ifndef DO_SENSOR_H
#define DO_SENSOR_H

#include "esp_err.h"
#include "driver/adc.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float do_mg_l;        // Dissolved oxygen in mg/L
    float do_percent;     // Dissolved oxygen as percentage saturation
    float temperature;    // Temperature for compensation (Celsius)
    uint16_t raw_adc;     // Raw ADC reading
    bool valid;           // True if reading is valid
} do_reading_t;

/**
 * @brief Initialize DO sensor
 * @param adc_channel ADC channel for DO sensor
 * @return ESP_OK on success
 */
esp_err_t do_sensor_init(adc1_channel_t adc_channel);

/**
 * @brief Read DO value
 * @param do_mg_l Pointer to store DO value (mg/L)
 * @param temperature Water temperature for compensation (Celsius)
 * @return ESP_OK on success
 */
esp_err_t do_sensor_read(float *do_mg_l, float temperature);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t do_sensor_get_reading(do_reading_t *reading);

/**
 * @brief Calibrate DO sensor (two-point calibration)
 * @param known_do_mg_l Known DO value for calibration (mg/L)
 * @param adc_value ADC reading at calibration point
 * @param temperature Temperature during calibration
 * @return ESP_OK on success
 */
esp_err_t do_sensor_calibrate(float known_do_mg_l, uint16_t adc_value, float temperature);

#endif // DO_SENSOR_H

