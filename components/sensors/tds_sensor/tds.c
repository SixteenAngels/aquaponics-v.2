/**
 * @file tds.c
 * @brief TDS/EC sensor implementation
 */

#include "tds.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "esp_adc_cal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TDS_SENSOR";
static adc1_channel_t tds_channel = ADC1_CHANNEL_MAX;
static tds_reading_t last_reading = {0};
static esp_adc_cal_characteristics_t adc_chars;
static float cal_factor = 1.0f;
static bool calibrated = false;

// TDS conversion constants
#define TDS_K_VALUE          0.55f    // TDS conversion factor (adjust for your sensor)
#define TDS_TEMP_COEFF       0.02f    // Temperature compensation coefficient
#define TDS_REF_TEMP         25.0f    // Reference temperature (Celsius)

esp_err_t tds_sensor_init(adc1_channel_t adc_channel)
{
    tds_channel = adc_channel;
    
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

    ESP_LOGI(TAG, "TDS sensor initialized on ADC channel %d", adc_channel);
    return ESP_OK;
}

esp_err_t tds_sensor_read(float *tds_value, float temperature)
{
    if (tds_channel == ADC1_CHANNEL_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
        int adc_raw = adc1_get_raw(tds_channel);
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
    
    // Convert voltage to TDS
    // TDS sensors output voltage proportional to conductivity
    // TDS (ppm) = K * voltage * compensation_factor
    float voltage_v = voltage / 1000.0f;
    
    // Temperature compensation
    float temp_compensation = 1.0f + TDS_TEMP_COEFF * (temperature - TDS_REF_TEMP);
    
    // Calculate TDS
    float tds = cal_factor * TDS_K_VALUE * voltage_v * temp_compensation;
    
    // Calculate EC (Electrical Conductivity) in µS/cm
    // EC ≈ TDS / 0.5 to 0.7 (depends on solution)
    float ec = tds / 0.64f;

    *tds_value = tds;
    last_reading.tds_value = tds;
    last_reading.ec_value = ec;
    last_reading.raw_adc = adc_avg;
    last_reading.temperature = temperature;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t tds_sensor_get_reading(tds_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

esp_err_t tds_sensor_calibrate(float known_tds, uint16_t adc_value)
{
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_value, &adc_chars);
    float voltage_v = voltage / 1000.0f;
    
    // Calculate calibration factor
    // known_tds = cal_factor * K * voltage
    cal_factor = known_tds / (TDS_K_VALUE * voltage_v);
    calibrated = true;

    ESP_LOGI(TAG, "TDS sensor calibrated: factor=%.4f", cal_factor);
    return ESP_OK;
}

