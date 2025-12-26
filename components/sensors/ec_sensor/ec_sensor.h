/**
 * @file ec_sensor.h
 * @brief Electrical Conductivity (EC) sensor driver
 */

#ifndef EC_SENSOR_H
#define EC_SENSOR_H

#include "esp_err.h"
#include "driver/adc.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float ec_value;       // EC in µS/cm (microsiemens per centimeter)
    float tds_value;      // TDS equivalent (ppm)
    float temperature;    // Temperature for compensation (Celsius)
    uint16_t raw_adc;     // Raw ADC reading
    bool valid;           // True if reading is valid
} ec_reading_t;

/**
 * @brief Initialize EC sensor
 * @param adc_channel ADC channel for EC sensor
 * @return ESP_OK on success
 */
esp_err_t ec_sensor_init(adc1_channel_t adc_channel);

/**
 * @brief Read EC value
 * @param ec_value Pointer to store EC value (µS/cm)
 * @param temperature Water temperature for compensation (Celsius)
 * @return ESP_OK on success
 */
esp_err_t ec_sensor_read(float *ec_value, float temperature);

/**
 * @brief Get last reading
 * @param reading Pointer to reading structure
 * @return ESP_OK on success
 */
esp_err_t ec_sensor_get_reading(ec_reading_t *reading);

/**
 * @brief Calibrate EC sensor
 * @param known_ec Known EC value for calibration (µS/cm)
 * @param adc_value ADC reading at calibration point
 * @param temperature Temperature during calibration
 * @return ESP_OK on success
 */
esp_err_t ec_sensor_calibrate(float known_ec, uint16_t adc_value, float temperature);

#endif // EC_SENSOR_H

