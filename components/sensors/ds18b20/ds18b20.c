/**
 * @file ds18b20.c
 * @brief DS18B20 temperature sensor implementation
 */

#include "ds18b20.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "DS18B20";
static gpio_num_t onewire_pin = GPIO_NUM_MAX;
static ds18b20_reading_t last_reading = {0};

// OneWire timing constants (microseconds)
#define OW_RESET_PULSE_US    480
#define OW_RESET_WAIT_US      70
#define OW_RESET_TIMEOUT_US   480
#define OW_BIT_0_LOW_US       65
#define OW_BIT_1_LOW_US       6
#define OW_READ_DELAY_US      9
#define OW_SLOT_TIME_US       60

static void onewire_low(void)
{
    gpio_set_direction(onewire_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(onewire_pin, 0);
}

static void onewire_high(void)
{
    gpio_set_direction(onewire_pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(onewire_pin, GPIO_PULLUP_ONLY);
}

static bool onewire_read_bit(void)
{
    bool bit;
    onewire_low();
    ets_delay_us(OW_BIT_0_LOW_US);
    onewire_high();
    ets_delay_us(OW_READ_DELAY_US);
    bit = gpio_get_level(onewire_pin);
    ets_delay_us(OW_SLOT_TIME_US - OW_READ_DELAY_US);
    return bit;
}

static void onewire_write_bit(bool bit)
{
    onewire_low();
    if (bit) {
        ets_delay_us(OW_BIT_1_LOW_US);
        onewire_high();
        ets_delay_us(OW_SLOT_TIME_US - OW_BIT_1_LOW_US);
    } else {
        ets_delay_us(OW_BIT_0_LOW_US);
        onewire_high();
        ets_delay_us(OW_SLOT_TIME_US - OW_BIT_0_LOW_US);
    }
}

static uint8_t onewire_read_byte(void)
{
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        byte |= (onewire_read_bit() << i);
    }
    return byte;
}

static void onewire_write_byte(uint8_t byte)
{
    for (int i = 0; i < 8; i++) {
        onewire_write_bit(byte & (1 << i));
    }
}

static bool onewire_reset(void)
{
    onewire_low();
    ets_delay_us(OW_RESET_PULSE_US);
    onewire_high();
    ets_delay_us(OW_RESET_WAIT_US);
    bool presence = !gpio_get_level(onewire_pin);
    ets_delay_us(OW_RESET_TIMEOUT_US - OW_RESET_WAIT_US);
    return presence;
}

esp_err_t ds18b20_init(gpio_num_t gpio_pin)
{
    onewire_pin = gpio_pin;
    onewire_high();
    
    // Reset and check for presence
    if (!onewire_reset()) {
        ESP_LOGW(TAG, "No DS18B20 device found on pin %d", gpio_pin);
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "DS18B20 initialized on pin %d", gpio_pin);
    return ESP_OK;
}

esp_err_t ds18b20_read_temperature(float *temperature)
{
    if (onewire_pin == GPIO_NUM_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    if (!onewire_reset()) {
        ESP_LOGW(TAG, "DS18B20 reset failed");
        last_reading.valid = false;
        return ESP_ERR_NOT_FOUND;
    }

    // Skip ROM (single device on bus)
    onewire_write_byte(0xCC);
    // Start temperature conversion
    onewire_write_byte(0x44);
    
    // Wait for conversion (750ms for 12-bit resolution)
    vTaskDelay(pdMS_TO_TICKS(750));

    if (!onewire_reset()) {
        ESP_LOGW(TAG, "DS18B20 reset failed after conversion");
        last_reading.valid = false;
        return ESP_ERR_NOT_FOUND;
    }

    // Skip ROM
    onewire_write_byte(0xCC);
    // Read scratchpad
    onewire_write_byte(0xBE);

    uint8_t data[9];
    for (int i = 0; i < 9; i++) {
        data[i] = onewire_read_byte();
    }

    // Convert to temperature
    int16_t raw = (data[1] << 8) | data[0];
    *temperature = raw / 16.0f;
    last_reading.temperature = *temperature;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t ds18b20_get_reading(ds18b20_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

