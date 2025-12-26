/**
 * @file turbidity.c
 * @brief Turbidity sensor implementation
 */

#include "turbidity.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "esp_adc_cal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TURBIDITY";
static adc1_channel_t turbidity_channel = ADC1_CHANNEL_MAX;
static turbidity_reading_t last_reading = {0};
static esp_adc_cal_characteristics_t adc_chars;
static float cal_factor = 1.0f;
static bool calibrated = false;

// Turbidity conversion constants
// Most turbidity sensors output voltage inversely proportional to turbidity
// Clear water = high voltage, cloudy water = low voltage
#define TURBIDITY_K_VALUE      0.5f    // Conversion factor (adjust for your sensor)
#define TURBIDITY_REF_VOLTAGE  3.3f    // Reference voltage (V)

esp_err_t turbidity_sensor_init(adc1_channel_t adc_channel)
{
    turbidity_channel = adc_channel;
    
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

    ESP_LOGI(TAG, "Turbidity sensor initialized on ADC channel %d", adc_channel);
    return ESP_OK;
}

esp_err_t turbidity_sensor_read(float *turbidity_ntu)
{
    if (turbidity_channel == ADC1_CHANNEL_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Read ADC multiple times and average
    uint32_t adc_sum = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
        int adc_raw = adc1_get_raw(turbidity_channel);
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
    
    // Convert voltage to turbidity (NTU)
    // Turbidity sensors typically: NTU = K * (Vref - V) / V
    // Higher voltage = clearer water = lower NTU
    float voltage_v = voltage / 1000.0f;
    
    // Calculate turbidity
    // Formula depends on sensor type - adjust based on your sensor datasheet
    float turbidity = cal_factor * TURBIDITY_K_VALUE * (TURBIDITY_REF_VOLTAGE - voltage_v) / voltage_v;
    
    // Clamp to reasonable range (0-4000 NTU typical)
    if (turbidity < 0.0f) turbidity = 0.0f;
    if (turbidity > 4000.0f) turbidity = 4000.0f;

    *turbidity_ntu = turbidity;
    last_reading.turbidity_ntu = turbidity;
    last_reading.raw_adc = adc_avg;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t turbidity_sensor_get_reading(turbidity_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

esp_err_t turbidity_sensor_calibrate(float known_ntu, uint16_t adc_value)
{
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_value, &adc_chars);
    float voltage_v = voltage / 1000.0f;
    
    // Calculate calibration factor
    float expected_turbidity = TURBIDITY_K_VALUE * (TURBIDITY_REF_VOLTAGE - voltage_v) / voltage_v;
    cal_factor = known_ntu / expected_turbidity;
    calibrated = true;

    ESP_LOGI(TAG, "Turbidity sensor calibrated: factor=%.4f", cal_factor);
    return ESP_OK;
}

