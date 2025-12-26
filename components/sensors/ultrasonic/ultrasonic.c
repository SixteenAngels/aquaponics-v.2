/**
 * @file ultrasonic.c
 * @brief Ultrasonic water level sensor implementation
 */

#include "ultrasonic.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ULTRASONIC";
static gpio_num_t trig_pin = GPIO_NUM_MAX;
static gpio_num_t echo_pin = GPIO_NUM_MAX;
static float max_distance_cm = 400.0f;
static float sensor_height_cm = 50.0f; // Default sensor height
static ultrasonic_reading_t last_reading = {0};

// Speed of sound in air at 20°C = 343 m/s = 0.0343 cm/µs
#define SOUND_SPEED_CM_PER_US    0.0343f
#define TRIGGER_PULSE_US         10
#define TIMEOUT_US               30000  // 30ms timeout (max ~5m range)

esp_err_t ultrasonic_init(gpio_num_t trig, gpio_num_t echo, float max_dist_cm)
{
    trig_pin = trig;
    echo_pin = echo;
    max_distance_cm = max_dist_cm;

    // Configure trigger pin as output
    gpio_config_t trig_cfg = {
        .pin_bit_mask = (1ULL << trig_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&trig_cfg);
    gpio_set_level(trig_pin, 0);

    // Configure echo pin as input
    gpio_config_t echo_cfg = {
        .pin_bit_mask = (1ULL << echo_pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&echo_cfg);

    ESP_LOGI(TAG, "Ultrasonic sensor initialized: trig=%d, echo=%d", trig_pin, echo_pin);
    return ESP_OK;
}

esp_err_t ultrasonic_read_distance(float *distance_cm)
{
    if (trig_pin == GPIO_NUM_MAX || echo_pin == GPIO_NUM_MAX) {
        return ESP_ERR_INVALID_STATE;
    }

    // Send trigger pulse
    gpio_set_level(trig_pin, 0);
    ets_delay_us(2);
    gpio_set_level(trig_pin, 1);
    ets_delay_us(TRIGGER_PULSE_US);
    gpio_set_level(trig_pin, 0);

    // Wait for echo to go high
    int timeout = 0;
    while (gpio_get_level(echo_pin) == 0 && timeout < TIMEOUT_US) {
        ets_delay_us(1);
        timeout++;
    }
    
    if (timeout >= TIMEOUT_US) {
        ESP_LOGW(TAG, "Echo timeout - no response");
        last_reading.valid = false;
        return ESP_ERR_TIMEOUT;
    }

    // Measure echo pulse width
    int64_t start_time = esp_timer_get_time();
    timeout = 0;
    while (gpio_get_level(echo_pin) == 1 && timeout < TIMEOUT_US) {
        ets_delay_us(1);
        timeout++;
    }
    int64_t end_time = esp_timer_get_time();

    if (timeout >= TIMEOUT_US) {
        ESP_LOGW(TAG, "Echo pulse timeout");
        last_reading.valid = false;
        return ESP_ERR_TIMEOUT;
    }

    // Calculate distance
    // Distance = (time * speed_of_sound) / 2 (divide by 2 because sound travels to object and back)
    int64_t pulse_duration_us = end_time - start_time;
    float distance = (pulse_duration_us * SOUND_SPEED_CM_PER_US) / 2.0f;

    // Validate reading
    if (distance < 2.0f || distance > max_distance_cm) {
        ESP_LOGW(TAG, "Distance out of range: %.2f cm", distance);
        last_reading.valid = false;
        return ESP_ERR_INVALID_RESPONSE;
    }

    *distance_cm = distance;
    last_reading.distance_cm = distance;
    
    // Calculate water level
    float water_level = sensor_height_cm - distance;
    if (water_level < 0) water_level = 0;
    last_reading.water_level_cm = water_level;
    last_reading.valid = true;

    return ESP_OK;
}

esp_err_t ultrasonic_calculate_water_level(float sensor_height, float distance_cm, float *water_level_cm)
{
    if (distance_cm < 0 || sensor_height < 0) {
        return ESP_ERR_INVALID_ARG;
    }

    float level = sensor_height - distance_cm;
    if (level < 0) level = 0;
    
    *water_level_cm = level;
    return ESP_OK;
}

esp_err_t ultrasonic_get_reading(ultrasonic_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *reading = last_reading;
    return ESP_OK;
}

void ultrasonic_set_sensor_height(float height_cm)
{
    sensor_height_cm = height_cm;
    ESP_LOGI(TAG, "Sensor height set to %.2f cm", height_cm);
}

