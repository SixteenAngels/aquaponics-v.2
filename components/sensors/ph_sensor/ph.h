/**
 * @file ph.h
 * @brief pH sensor driver
 */

#ifndef PH_SENSOR_H
#define PH_SENSOR_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float ph_value;     // pH value (0-14)
    uint16_t raw_adc;   // Raw ADC reading
    bool valid;         // True if reading is valid
} ph_reading_t;

/**
 * @brief Initialize pH sensor
 * @param adc_channel ADC channel for pH sensor
 * @return ESP_OK on success
 */
esp_err_t ph_sensor_init(adc1_channel_t adc_channel);

/**
 * @brief Read pH value
 * @param ph_value Pointer to store pH value
 * @return ESP_OK on success
 */
esp_err_t ph_sensor_read(float *ph_value);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t ph_sensor_get_reading(ph_reading_t *reading);

/**
 * @brief Calibrate pH sensor (two-point calibration)
 * @param ph_low Known pH value for low calibration point
 * @param adc_low ADC reading at low calibration point
 * @param ph_high Known pH value for high calibration point
 * @param adc_high ADC reading at high calibration point
 * @return ESP_OK on success
 */
esp_err_t ph_sensor_calibrate(float ph_low, uint16_t adc_low, float ph_high, uint16_t adc_high);

#endif // PH_SENSOR_H

