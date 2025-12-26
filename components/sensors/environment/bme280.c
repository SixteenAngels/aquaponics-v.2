/**
 * @file bme280.c
 * @brief BME280 environment sensor implementation
 */

#include "bme280.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "BME280";
static i2c_port_t i2c_port = I2C_NUM_MAX;
static uint8_t device_addr = 0;
static bme280_reading_t last_reading = {0};

// BME280 register addresses
#define BME280_REG_DIG_T1    0x88
#define BME280_REG_DIG_T2    0x8A
#define BME280_REG_DIG_T3    0x8C
#define BME280_REG_DIG_P1    0x8E
#define BME280_REG_DIG_P2    0x90
#define BME280_REG_DIG_P3    0x92
#define BME280_REG_DIG_P4    0x94
#define BME280_REG_DIG_P5    0x96
#define BME280_REG_DIG_P6    0x98
#define BME280_REG_DIG_P7    0x9A
#define BME280_REG_DIG_P8    0x9C
#define BME280_REG_DIG_P9    0x9E
#define BME280_REG_DIG_H1    0xA1
#define BME280_REG_DIG_H2    0xE1
#define BME280_REG_DIG_H3    0xE3
#define BME280_REG_DIG_H4    0xE4
#define BME280_REG_DIG_H5    0xE5
#define BME280_REG_DIG_H6    0xE7
#define BME280_REG_CHIPID    0xD0
#define BME280_REG_VERSION   0xD1
#define BME280_REG_SOFTRESET 0xE0
#define BME280_REG_CTRL_HUM  0xF2
#define BME280_REG_STATUS    0xF3
#define BME280_REG_CTRL_MEAS 0xF4
#define BME280_REG_CONFIG    0xF5
#define BME280_REG_PRESS_MSB 0xF7
#define BME280_REG_TEMP_MSB  0xFA
#define BME280_REG_HUM_MSB   0xFD

// Calibration data
static struct {
    uint16_t dig_T1;
    int16_t dig_T2, dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
    uint8_t dig_H1;
    int16_t dig_H2, dig_H3;
    int8_t dig_H4, dig_H5, dig_H6;
} calib_data;

static esp_err_t bme280_read_reg(uint8_t reg_addr, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_READ, true);
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(i2c_port, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t bme280_write_reg(uint8_t reg_addr, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(i2c_port, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static uint16_t read_u16_le(uint8_t *data)
{
    return data[0] | (data[1] << 8);
}

static int16_t read_s16_le(uint8_t *data)
{
    return (int16_t)read_u16_le(data);
}

esp_err_t bme280_init(i2c_port_t i2c_num, uint8_t i2c_addr)
{
    i2c_port = i2c_num;
    device_addr = i2c_addr;

    // Check chip ID
    uint8_t chip_id;
    if (bme280_read_reg(BME280_REG_CHIPID, &chip_id, 1) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read chip ID");
        return ESP_ERR_NOT_FOUND;
    }

    if (chip_id != 0x60) {
        ESP_LOGE(TAG, "Invalid chip ID: 0x%02X (expected 0x60)", chip_id);
        return ESP_ERR_NOT_FOUND;
    }

    // Soft reset
    bme280_write_reg(BME280_REG_SOFTRESET, 0xB6);
    vTaskDelay(pdMS_TO_TICKS(10));

    // Read calibration data
    uint8_t calib[24];
    bme280_read_reg(BME280_REG_DIG_T1, calib, 24);
    calib_data.dig_T1 = read_u16_le(&calib[0]);
    calib_data.dig_T2 = read_s16_le(&calib[2]);
    calib_data.dig_T3 = read_s16_le(&calib[4]);
    calib_data.dig_P1 = read_u16_le(&calib[6]);
    calib_data.dig_P2 = read_s16_le(&calib[8]);
    calib_data.dig_P3 = read_s16_le(&calib[10]);
    calib_data.dig_P4 = read_s16_le(&calib[12]);
    calib_data.dig_P5 = read_s16_le(&calib[14]);
    calib_data.dig_P6 = read_s16_le(&calib[16]);
    calib_data.dig_P7 = read_s16_le(&calib[18]);
    calib_data.dig_P8 = read_s16_le(&calib[20]);
    calib_data.dig_P9 = read_s16_le(&calib[22]);

    bme280_read_reg(BME280_REG_DIG_H1, &calib_data.dig_H1, 1);
    bme280_read_reg(BME280_REG_DIG_H2, calib, 7);
    calib_data.dig_H2 = read_s16_le(&calib[0]);
    calib_data.dig_H3 = calib[2];
    calib_data.dig_H4 = (calib[3] << 4) | (calib[4] & 0x0F);
    calib_data.dig_H5 = (calib[5] << 4) | (calib[4] >> 4);
    calib_data.dig_H6 = (int8_t)calib[6];

    // Configure sensor
    bme280_write_reg(BME280_REG_CTRL_HUM, 0x05);  // Humidity oversampling x16
    bme280_write_reg(BME280_REG_CTRL_MEAS, 0xB7); // Temp/Press oversampling x16, normal mode
    bme280_write_reg(BME280_REG_CONFIG, 0xA0);    // Standby 1000ms, filter x16

    ESP_LOGI(TAG, "BME280 initialized on I2C 0x%02X", i2c_addr);
    return ESP_OK;
}

esp_err_t bme280_read(bme280_reading_t *reading)
{
    if (i2c_port == I2C_NUM_MAX || reading == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    // Wait for measurement to complete
    uint8_t status;
    int retries = 10;
    do {
        vTaskDelay(pdMS_TO_TICKS(10));
        bme280_read_reg(BME280_REG_STATUS, &status, 1);
        retries--;
    } while ((status & 0x08) && retries > 0);

    // Read pressure, temperature, and humidity
    uint8_t data[8];
    if (bme280_read_reg(BME280_REG_PRESS_MSB, data, 8) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read sensor data");
        last_reading.valid = false;
        return ESP_ERR_INVALID_RESPONSE;
    }

    // Parse raw values
    int32_t adc_p = (data[0] << 12) | (data[1] << 4) | (data[2] >> 4);
    int32_t adc_t = (data[3] << 12) | (data[4] << 4) | (data[5] >> 4);
    int32_t adc_h = (data[6] << 8) | data[7];

    // Temperature compensation (simplified)
    int32_t var1 = ((((adc_t >> 3) - ((int32_t)calib_data.dig_T1 << 1))) * 
                    ((int32_t)calib_data.dig_T2)) >> 11;
    int32_t var2 = (((((adc_t >> 4) - ((int32_t)calib_data.dig_T1)) * 
                      ((adc_t >> 4) - ((int32_t)calib_data.dig_T1))) >> 12) * 
                    ((int32_t)calib_data.dig_T3)) >> 14;
    int32_t t_fine = var1 + var2;
    float temperature = ((t_fine * 5 + 128) >> 8) / 100.0f;

    // Pressure compensation (simplified)
    int64_t var1_p = ((int64_t)t_fine) - 128000;
    int64_t var2_p = var1_p * var1_p * (int64_t)calib_data.dig_P6;
    var2_p = var2_p + ((var1_p * (int64_t)calib_data.dig_P5) << 17);
    var2_p = var2_p + (((int64_t)calib_data.dig_P4) << 35);
    var1_p = ((var1_p * var1_p * (int64_t)calib_data.dig_P3) >> 8) + 
             ((var1_p * (int64_t)calib_data.dig_P2) << 12);
    var1_p = (((((int64_t)1) << 47) + var1_p)) * ((int64_t)calib_data.dig_P1) >> 33;
    if (var1_p == 0) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    int64_t p = 1048576 - adc_p;
    p = (((p << 31) - var2_p) * 3125) / var1_p;
    var1_p = (((int64_t)calib_data.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2_p = (((int64_t)calib_data.dig_P8) * p) >> 19;
    p = ((p + var1_p + var2_p) >> 8) + (((int64_t)calib_data.dig_P7) << 4);
    float pressure = (float)p / 256.0f / 100.0f; // Convert to hPa

    // Humidity compensation
    int32_t v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_h << 14) - (((int32_t)calib_data.dig_H4) << 20) - 
                    (((int32_t)calib_data.dig_H5) * v_x1_u32r)) + ((int32_t)16384)) >> 15) * 
                 (((((((v_x1_u32r * ((int32_t)calib_data.dig_H6)) >> 10) * 
                      (((v_x1_u32r * ((int32_t)calib_data.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + 
                    ((int32_t)2097152)) * ((int32_t)calib_data.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * 
                                ((int32_t)calib_data.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0) ? 0 : v_x1_u32r;
    v_x1_u32r = (v_x1_u32r > 419430400) ? 419430400 : v_x1_u32r;
    float humidity = (v_x1_u32r >> 12) / 1024.0f;

    reading->temperature = temperature;
    reading->humidity = humidity;
    reading->pressure = pressure;
    reading->valid = true;

    last_reading = *reading;

    return ESP_OK;
}

esp_err_t bme280_get_reading(bme280_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

