/**
 * @file ph.c
 * @brief pH sensor implementation
 */

#include "ph.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "esp_adc_cal.h"

static const char *TAG = "PH_SENSOR";
static adc1_channel_t ph_channel = ADC1_CHANNEL_MAX;
static ph_reading_t last_reading = {0};
static esp_adc_cal_characteristics_t adc_chars;
static float cal_slope = 1.0f;
static float cal_offset = 0.0f;
static bool calibrated = false;

// Default calibration values (adjust based on your sensor)
#define PH_DEFAULT_SLOPE    -0.0178f  // Typical for analog pH sensors
#define PH_DEFAULT_OFFSET   7.0f      // Neutral pH offset

esp_err_t ph_sensor_init(adc1_channel_t adc_channel)
{
    ph_channel = adc_channel;
    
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

    // Use default calibration if not calibrated
    cal_slope = PH_DEFAULT_SLOPE;
    cal_offset = PH_DEFAULT_OFFSET;

    ESP_LOGI(TAG, "pH sensor initialized on ADC channel %d", adc_channel);
    return ESP_OK;
}

esp_err_t ph_sensor_read(float *ph_value)
{
    if (ph_channel == ADC1_CHANNEL_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
        int adc_raw = adc1_get_raw(ph_channel);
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
    
    // Convert voltage to pH (simplified linear conversion)
    // pH sensors typically output: pH = (voltage_mv - offset) / slope
    // Adjust formula based on your specific sensor
    float ph = (voltage / 1000.0f - cal_offset) / cal_slope;
    
    // Clamp to valid pH range
    if (ph < 0.0f) ph = 0.0f;
    if (ph > 14.0f) ph = 14.0f;

    *ph_value = ph;
    last_reading.ph_value = ph;
    last_reading.raw_adc = adc_avg;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t ph_sensor_get_reading(ph_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

esp_err_t ph_sensor_calibrate(float ph_low, uint16_t adc_low, float ph_high, uint16_t adc_high)
{
    if (adc_low == adc_high) {
        return ESP_ERR_INVALID_ARG;
    }

    // Calculate slope and offset from two calibration points
    // pH = m * voltage + b
    uint32_t voltage_low = esp_adc_cal_raw_to_voltage(adc_low, &adc_chars);
    uint32_t voltage_high = esp_adc_cal_raw_to_voltage(adc_high, &adc_chars);
    
    float v_low = voltage_low / 1000.0f;
    float v_high = voltage_high / 1000.0f;
    
    cal_slope = (ph_high - ph_low) / (v_high - v_low);
    cal_offset = ph_low - cal_slope * v_low;
    calibrated = true;

    ESP_LOGI(TAG, "pH sensor calibrated: slope=%.4f, offset=%.4f", cal_slope, cal_offset);
    return ESP_OK;
}

