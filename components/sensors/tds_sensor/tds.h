/**
 * @file tds.h
 * @brief TDS/EC sensor driver
 */

#ifndef TDS_SENSOR_H
#define TDS_SENSOR_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float tds_value;    // TDS in ppm
    float ec_value;     // EC in µS/cm
    uint16_t raw_adc;   // Raw ADC reading
    float temperature;  // Temperature for compensation (Celsius)
    bool valid;         // True if reading is valid
} tds_reading_t;

/**
 * @brief Initialize TDS sensor
 * @param adc_channel ADC channel for TDS sensor
 * @return ESP_OK on success
 */
esp_err_t tds_sensor_init(adc1_channel_t adc_channel);

/**
 * @brief Read TDS value
 * @param tds_value Pointer to store TDS value (ppm)
 * @param temperature Water temperature for compensation (Celsius)
 * @return ESP_OK on success
 */
esp_err_t tds_sensor_read(float *tds_value, float temperature);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t tds_sensor_get_reading(tds_reading_t *reading);

/**
 * @brief Calibrate TDS sensor
 * @param known_tds Known TDS value for calibration (ppm)
 * @param adc_value ADC reading at calibration point
 * @return ESP_OK on success
 */
esp_err_t tds_sensor_calibrate(float known_tds, uint16_t adc_value);

#endif // TDS_SENSOR_H

