/**
 * @file ec_sensor.c
 * @brief Electrical Conductivity sensor implementation
 */

#include "ec_sensor.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "esp_adc_cal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "EC_SENSOR";
static adc1_channel_t ec_channel = ADC1_CHANNEL_MAX;
static ec_reading_t last_reading = {0};
static esp_adc_cal_characteristics_t adc_chars;
static float cal_factor = 1.0f;
static bool calibrated = false;

// EC conversion constants
#define EC_K_VALUE          0.5f    // EC conversion factor (adjust for your sensor)
#define EC_TEMP_COEFF       0.019f  // Temperature compensation coefficient (2%/°C)
#define EC_REF_TEMP         25.0f   // Reference temperature (Celsius)
#define EC_TO_TDS_FACTOR    0.64f   // TDS ≈ EC * 0.64 (typical for most solutions)

esp_err_t ec_sensor_init(adc1_channel_t adc_channel)
{
    ec_channel = adc_channel;
    
    // Characterize ADC
    esp_adc_cal_value_t val_type = esp_adc_cal_characterize(
        ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, &adc_chars);
    
    if (val_type == ESP_ADC_CAL_VAL_EFUSE_TP) {
        ESP_LOGI(TAG, "Characterized using Two Point Value");
    } else if (val_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
        ESP_LOGI(TAG, "Characterized using eFuse Vref");
    } else {
        ESP_LOGI(TAG, "Characterized using Default Vref");
    }

    ESP_LOGI(TAG, "EC sensor initialized on ADC channel %d", adc_channel);
    return ESP_OK;
}

esp_err_t ec_sensor_read(float *ec_value, float temperature)
{
    if (ec_channel == ADC1_CHANNEL_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
        int adc_raw = adc1_get_raw(ec_channel);
        if (adc_raw < 0) {
            ESP_LOGW(TAG, "Failed to read ADC");
            last_reading.valid = false;
            return ESP_ERR_INVALID_RESPONSE;
        }
        adc_sum += adc_raw;
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    uint16_t adc_avg = adc_sum / samples;
    
    // Convert to voltage (mV)
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_avg, &adc_chars);
    
    // Convert voltage to EC (µS/cm)
    // EC sensors output voltage proportional to conductivity
    float voltage_v = voltage / 1000.0f;
    
    // Temperature compensation
    // EC increases ~2% per degree Celsius
    float temp_compensation = 1.0f + EC_TEMP_COEFF * (temperature - EC_REF_TEMP);
    
    // Calculate EC
    // EC (µS/cm) = K * voltage * temp_compensation * cal_factor
    float ec = cal_factor * EC_K_VALUE * voltage_v * temp_compensation;
    
    // Clamp to reasonable range (0-20000 µS/cm typical for aquaponics)
    if (ec < 0.0f) ec = 0.0f;
    if (ec > 20000.0f) ec = 20000.0f;

    // Calculate TDS equivalent (ppm)
    // TDS ≈ EC * 0.64 (typical conversion factor)
    float tds = ec * EC_TO_TDS_FACTOR;

    *ec_value = ec;
    last_reading.ec_value = ec;
    last_reading.tds_value = tds;
    last_reading.temperature = temperature;
    last_reading.raw_adc = adc_avg;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t ec_sensor_get_reading(ec_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

esp_err_t ec_sensor_calibrate(float known_ec, uint16_t adc_value, float temperature)
{
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_value, &adc_chars);
    float voltage_v = voltage / 1000.0f;
    
    // Temperature compensation
    float temp_compensation = 1.0f + EC_TEMP_COEFF * (temperature - EC_REF_TEMP);
    
    // Calculate calibration factor
    // known_ec = cal_factor * K * voltage * temp_compensation
    cal_factor = known_ec / (EC_K_VALUE * voltage_v * temp_compensation);
    calibrated = true;

    ESP_LOGI(TAG, "EC sensor calibrated: factor=%.4f", cal_factor);
    return ESP_OK;
}

