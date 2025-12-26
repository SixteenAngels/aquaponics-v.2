/**
 * @file system_init.c
 * @brief System initialization functions
 */

#include "system_init.h"
#include "pinmap.h"
#include "config.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "SYSTEM_INIT";

esp_err_t system_init_gpio(void)
{
    esp_err_t ret = ESP_OK;

    // Configure relay pins as outputs (initially LOW = OFF)
    gpio_config_t relay_cfg = {
        .pin_bit_mask = (1ULL << RELAY_PUMP_PIN) |
                        (1ULL << RELAY_AIR_PIN) |
                        (1ULL << RELAY_LIGHT_PIN) |
                        (1ULL << RELAY_HEATER_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ret = gpio_config(&relay_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure relay GPIOs");
        return ret;
    }

    // Set all relays OFF (LOW = relay OFF)
    gpio_set_level(RELAY_PUMP_PIN, 0);
    gpio_set_level(RELAY_AIR_PIN, 0);
    gpio_set_level(RELAY_LIGHT_PIN, 0);
    gpio_set_level(RELAY_HEATER_PIN, 0);

    // Configure buzzer as output
    gpio_config_t buzzer_cfg = {
        .pin_bit_mask = (1ULL << BUZZER_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ret = gpio_config(&buzzer_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure buzzer GPIO");
        return ret;
    }
    gpio_set_level(BUZZER_PIN, 0);

    // Configure status LED
    gpio_config_t led_cfg = {
        .pin_bit_mask = (1ULL << LED_STATUS_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ret = gpio_config(&led_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LED GPIO");
        return ret;
    }

    // Configure ultrasonic sensor pins
    gpio_config_t ultrasonic_cfg = {
        .pin_bit_mask = (1ULL << ULTRASONIC_TRIG_PIN) |
                        (1ULL << ULTRASONIC_ECHO_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&ultrasonic_cfg);
    gpio_set_level(ULTRASONIC_TRIG_PIN, 0);

    // Configure echo pin as input
    ultrasonic_cfg.pin_bit_mask = (1ULL << ULTRASONIC_ECHO_PIN);
    ultrasonic_cfg.mode = GPIO_MODE_INPUT;
    gpio_config(&ultrasonic_cfg);

    ESP_LOGI(TAG, "GPIO initialization complete");
    return ESP_OK;
}

esp_err_t system_init_adc(void)
{
    // Configure ADC1 for all analog sensors
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(PH_ADC_CHANNEL, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(TDS_ADC_CHANNEL, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(TURBIDITY_ADC_CHANNEL, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(DO_ADC_CHANNEL, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(EC_ADC_CHANNEL, ADC_ATTEN_DB_11);

    ESP_LOGI(TAG, "ADC initialization complete (pH, TDS, Turbidity, DO, EC)");
    return ESP_OK;
}

esp_err_t system_init_i2c(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ
    };

    esp_err_t ret = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure I2C parameters");
        return ret;
    }

    ret = i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to install I2C driver");
        return ret;
    }

    ESP_LOGI(TAG, "I2C initialization complete");
    return ESP_OK;
}

esp_err_t system_init_nvs(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated and needs to be erased
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "NVS initialization complete");
    return ESP_OK;
}

esp_err_t system_init_all(void)
{
    ESP_LOGI(TAG, "Initializing system...");

    esp_err_t ret = system_init_nvs();
    if (ret != ESP_OK) return ret;

    ret = system_init_gpio();
    if (ret != ESP_OK) return ret;

    ret = system_init_adc();
    if (ret != ESP_OK) return ret;

    ret = system_init_i2c();
    if (ret != ESP_OK) return ret;

    ESP_LOGI(TAG, "System initialization complete");
    return ESP_OK;
}

