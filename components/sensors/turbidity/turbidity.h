/**
 * @file turbidity.h
 * @brief Turbidity sensor driver (cloudiness/suspended particles)
 */

#ifndef TURBIDITY_SENSOR_H
#define TURBIDITY_SENSOR_H

#include "esp_err.h"
#include "driver/adc.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float turbidity_ntu;  // Turbidity in NTU (Nephelometric Turbidity Units)
    uint16_t raw_adc;     // Raw ADC reading
    bool valid;           // True if reading is valid
} turbidity_reading_t;

/**
 * @brief Initialize turbidity sensor
 * @param adc_channel ADC channel for turbidity sensor
 * @return ESP_OK on success
 */
esp_err_t turbidity_sensor_init(adc1_channel_t adc_channel);

/**
 * @brief Read turbidity value
 * @param turbidity_ntu Pointer to store turbidity value (NTU)
 * @return ESP_OK on success
 */
esp_err_t turbidity_sensor_read(float *turbidity_ntu);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t turbidity_sensor_get_reading(turbidity_reading_t *reading);

/**
 * @brief Calibrate turbidity sensor
 * @param known_ntu Known turbidity value for calibration (NTU)
 * @param adc_value ADC reading at calibration point
 * @return ESP_OK on success
 */
esp_err_t turbidity_sensor_calibrate(float known_ntu, uint16_t adc_value);

#endif // TURBIDITY_SENSOR_H

