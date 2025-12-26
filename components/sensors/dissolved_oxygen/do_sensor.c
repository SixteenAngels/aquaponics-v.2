/**
 * @file do_sensor.c
 * @brief Dissolved Oxygen sensor implementation
 */

#include "do_sensor.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "esp_adc_cal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "DO_SENSOR";
static adc1_channel_t do_channel = ADC1_CHANNEL_MAX;
static do_reading_t last_reading = {0};
static esp_adc_cal_characteristics_t adc_chars;
static float cal_slope = 1.0f;
static float cal_offset = 0.0f;
static bool calibrated = false;

// DO sensor constants
#define DO_K_VALUE          0.1f    // Conversion factor (adjust for your sensor)
#define DO_TEMP_COEFF       0.02f   // Temperature compensation coefficient
#define DO_REF_TEMP        25.0f   // Reference temperature (Celsius)
#define DO_SATURATION_100   8.24f   // DO saturation at 100% (mg/L at 25°C, sea level)

esp_err_t do_sensor_init(adc1_channel_t adc_channel)
{
    do_channel = adc_channel;
    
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

    ESP_LOGI(TAG, "DO sensor initialized on ADC channel %d", adc_channel);
    return ESP_OK;
}

esp_err_t do_sensor_read(float *do_mg_l, float temperature)
{
    if (do_channel == ADC1_CHANNEL_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
        int adc_raw = adc1_get_raw(do_channel);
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
    
    // Convert voltage to DO (mg/L)
    // DO sensors output voltage proportional to oxygen concentration
    float voltage_v = voltage / 1000.0f;
    
    // Temperature compensation
    float temp_compensation = 1.0f + DO_TEMP_COEFF * (temperature - DO_REF_TEMP);
    
    // Calculate DO in mg/L
    // Formula: DO = (voltage * K * temp_compensation) + offset
    float do_value = (cal_slope * DO_K_VALUE * voltage_v * temp_compensation) + cal_offset;
    
    // Clamp to reasonable range (0-20 mg/L typical)
    if (do_value < 0.0f) do_value = 0.0f;
    if (do_value > 20.0f) do_value = 20.0f;

    // Calculate percentage saturation
    // Simplified: % = (DO / saturation_at_temp) * 100
    // Saturation decreases with temperature
    float saturation_at_temp = DO_SATURATION_100 * (1.0f - 0.0001f * (temperature - DO_REF_TEMP));
    float do_percent = (do_value / saturation_at_temp) * 100.0f;
    if (do_percent > 100.0f) do_percent = 100.0f;

    *do_mg_l = do_value;
    last_reading.do_mg_l = do_value;
    last_reading.do_percent = do_percent;
    last_reading.temperature = temperature;
    last_reading.raw_adc = adc_avg;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t do_sensor_get_reading(do_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

esp_err_t do_sensor_calibrate(float known_do_mg_l, uint16_t adc_value, float temperature)
{
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_value, &adc_chars);
    float voltage_v = voltage / 1000.0f;
    
    // Temperature compensation
    float temp_compensation = 1.0f + DO_TEMP_COEFF * (temperature - DO_REF_TEMP);
    
    // Calculate calibration parameters
    // known_do = (slope * K * voltage * temp_comp) + offset
    // For single-point calibration, assume offset = 0
    cal_slope = known_do_mg_l / (DO_K_VALUE * voltage_v * temp_compensation);
    cal_offset = 0.0f; // Could be calculated with two-point calibration
    calibrated = true;

    ESP_LOGI(TAG, "DO sensor calibrated: slope=%.4f, offset=%.4f", cal_slope, cal_offset);
    return ESP_OK;
}

