/**
 * @file relay.c
 * @brief Relay control implementation
 */

#include "relay.h"
#include "pinmap.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "RELAY";
static bool relay_states[RELAY_MAX] = {false, false, false, false};

// GPIO pin mapping for relays
static const gpio_num_t relay_pins[RELAY_MAX] = {
    [RELAY_PUMP] = RELAY_PUMP_PIN,
    [RELAY_AIR] = RELAY_AIR_PIN,
    [RELAY_LIGHT] = RELAY_LIGHT_PIN,
    [RELAY_HEATER] = RELAY_HEATER_PIN
};

esp_err_t relay_init(void)
{
    // Relays are initialized in system_init_gpio()
    // All relays start OFF (LOW = relay OFF)
    for (int i = 0; i < RELAY_MAX; i++) {
        relay_states[i] = false;
        gpio_set_level(relay_pins[i], 0);
    }

    ESP_LOGI(TAG, "Relay module initialized (all OFF)");
    return ESP_OK;
}

esp_err_t relay_set(relay_id_t relay_id, bool state)
{
    if (relay_id >= RELAY_MAX) {
        return ESP_ERR_INVALID_ARG;
    }

    // Set GPIO level (HIGH = relay ON, LOW = relay OFF)
    gpio_set_level(relay_pins[relay_id], state ? 1 : 0);
    relay_states[relay_id] = state;

    const char *relay_names[] = {"PUMP", "AIR", "LIGHT", "HEATER"};
    ESP_LOGI(TAG, "Relay %s: %s", relay_names[relay_id], state ? "ON" : "OFF");
    
    return ESP_OK;
}

esp_err_t relay_get(relay_id_t relay_id, bool *state)
{
    if (relay_id >= RELAY_MAX || state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    *state = relay_states[relay_id];
    return ESP_OK;
}

esp_err_t relay_toggle(relay_id_t relay_id)
{
    if (relay_id >= RELAY_MAX) {
        return ESP_ERR_INVALID_ARG;
    }

    bool new_state = !relay_states[relay_id];
    return relay_set(relay_id, new_state);
}

esp_err_t relay_all_off(void)
{
    for (int i = 0; i < RELAY_MAX; i++) {
        relay_set(i, false);
    }
    ESP_LOGI(TAG, "All relays turned OFF");
    return ESP_OK;
}

