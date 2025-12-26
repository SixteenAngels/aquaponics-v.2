/**
 * @file wifi_manager.c
 * @brief Tasmota-style two-phase WiFi manager implementation
 */

#include "wifi_manager.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_mac.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "WIFI_MANAGER";
static const char *NVS_NAMESPACE = "wifi_config";
static const char *NVS_KEY_SSID = "ssid";
static const char *NVS_KEY_PASSWORD = "password";

static wifi_phase_t current_phase = WIFI_PHASE_1_AP;
static wifi_state_t current_state = WIFI_STATE_INIT;
static esp_netif_t *ap_netif = NULL;
static esp_netif_t *sta_netif = NULL;
static bool credentials_saved = false;

// Event handler
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_AP_START:
                ESP_LOGI(TAG, "AP started");
                current_state = WIFI_STATE_AP_READY;
                break;

            case WIFI_EVENT_AP_STOP:
                ESP_LOGI(TAG, "AP stopped");
                break;

            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "STA started");
                current_state = WIFI_STATE_STA_CONNECTING;
                esp_wifi_connect();
                break;

            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "STA connected to AP");
                break;

            case WIFI_EVENT_STA_DISCONNECTED:
                {
                    wifi_event_sta_disconnected_t* disconnected = 
                        (wifi_event_sta_disconnected_t*) event_data;
                    ESP_LOGW(TAG, "STA disconnected: reason=%d", disconnected->reason);
                    current_state = WIFI_STATE_STA_DISCONNECTED;
                    
                    // Only auto-reconnect in Phase 2
                    if (current_phase == WIFI_PHASE_2_STA) {
                        ESP_LOGI(TAG, "Attempting to reconnect...");
                        esp_wifi_connect();
                    }
                }
                break;

            default:
                break;
        }
    } else if (event_base == IP_EVENT) {
        if (event_id == IP_EVENT_STA_GOT_IP) {
            ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
            ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
            current_state = WIFI_STATE_STA_CONNECTED;
            
            // Phase 2: Disable AP when STA connects
            if (current_phase == WIFI_PHASE_2_STA) {
                ESP_LOGI(TAG, "STA connected - disabling AP mode");
                esp_wifi_set_mode(WIFI_MODE_STA);
                
                // Stop and destroy AP netif
                if (ap_netif != NULL) {
                    esp_netif_destroy(ap_netif);
                    ap_netif = NULL;
                }
            }
        }
    }
}

esp_err_t wifi_manager_init(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Register event handlers
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        NULL));

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    // Check for saved credentials
    credentials_saved = wifi_manager_has_credentials();

    ESP_LOGI(TAG, "WiFi manager initialized");
    return ESP_OK;
}

esp_err_t wifi_manager_get_ap_ssid(char *ssid, size_t len)
{
    if (ssid == NULL || len < 32) {
        return ESP_ERR_INVALID_ARG;
    }

    // Get MAC address (use SoftAP MAC)
    uint8_t mac[6];
    esp_err_t ret = esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
    if (ret != ESP_OK) {
        return ret;
    }

    // Tasmota-style naming: tasmota_XXXXXX-####
    // XXXXXX = last 6 hex digits (bytes 3,4,5)
    // #### = last 4 hex digits (bytes 4,5)
    snprintf(ssid, len, "tasmota_%02X%02X%02X-%02X%02X",
             mac[3], mac[4], mac[5], mac[4], mac[5]);

    return ESP_OK;
}

esp_err_t wifi_manager_start_phase1(void)
{
    current_phase = WIFI_PHASE_1_AP;
    current_state = WIFI_STATE_AP_STARTING;

    // Create AP netif
    ap_netif = esp_netif_create_default_wifi_ap();
    if (ap_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create AP netif");
        return ESP_ERR_NO_MEM;
    }

    // Get Tasmota-style AP SSID
    char ap_ssid[32];
    wifi_manager_get_ap_ssid(ap_ssid, sizeof(ap_ssid));

    // Configure AP
    wifi_config_t wifi_config = {
        .ap = {
            .ssid_len = strlen(ap_ssid),
            .channel = 1,
            .password = "",  // OPEN network (no password)
            .max_connection = 4,
            .authmode = WIFI_AUTH_OPEN,  // OPEN network
        },
    };
    strncpy((char*)wifi_config.ap.ssid, ap_ssid, sizeof(wifi_config.ap.ssid));

    // Set AP IP to 192.168.4.1 (Tasmota standard)
    esp_netif_ip_info_t ip_info;
    IP4_ADDR(&ip_info.ip, 192, 168, 4, 1);
    IP4_ADDR(&ip_info.gw, 192, 168, 4, 1);
    IP4_ADDR(&ip_info.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(ap_netif);
    esp_netif_set_ip_info(ap_netif, &ip_info);
    esp_netif_dhcps_start(ap_netif);

    // Start WiFi in AP mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Phase 1 started: AP mode - SSID: %s, IP: 192.168.4.1", ap_ssid);
    return ESP_OK;
}

esp_err_t wifi_manager_start_phase2(const char *ssid, const char *password)
{
    current_phase = WIFI_PHASE_2_STA;
    current_state = WIFI_STATE_STA_CONNECTING;

    // Create STA netif
    sta_netif = esp_netif_create_default_wifi_sta();
    if (sta_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create STA netif");
        return ESP_ERR_NO_MEM;
    }

    // Configure STA
    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    if (ssid != NULL) {
        strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    }
    if (password != NULL && strlen(password) > 0) {
        strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));
    }

    // Start WiFi in STA mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Phase 2 started: STA mode - connecting to: %s", ssid ? ssid : "saved credentials");
    return ESP_OK;
}

wifi_phase_t wifi_manager_get_phase(void)
{
    return current_phase;
}

wifi_state_t wifi_manager_get_state(void)
{
    return current_state;
}

bool wifi_manager_is_connected(void)
{
    return (current_state == WIFI_STATE_STA_CONNECTED);
}

esp_err_t wifi_manager_get_ip(char *ip_str, size_t len)
{
    if (ip_str == NULL || len < 16) {
        return ESP_ERR_INVALID_ARG;
    }

    if (sta_netif == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_netif_ip_info_t ip_info;
    esp_err_t ret = esp_netif_get_ip_info(sta_netif, &ip_info);
    if (ret != ESP_OK) {
        return ret;
    }

    snprintf(ip_str, len, IPSTR, IP2STR(&ip_info.ip));
    return ESP_OK;
}

bool wifi_manager_has_credentials(void)
{
    nvs_handle_t nvs_handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle) != ESP_OK) {
        return false;
    }

    size_t required_size = 0;
    esp_err_t ret = nvs_get_str(nvs_handle, NVS_KEY_SSID, NULL, &required_size);
    nvs_close(nvs_handle);

    return (ret == ESP_OK && required_size > 0);
}

esp_err_t wifi_manager_save_credentials(const char *ssid, const char *password)
{
    if (ssid == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = nvs_set_str(nvs_handle, NVS_KEY_SSID, ssid);
    if (ret == ESP_OK && password != NULL) {
        ret = nvs_set_str(nvs_handle, NVS_KEY_PASSWORD, password);
    }
    if (ret == ESP_OK) {
        ret = nvs_commit(nvs_handle);
        if (ret == ESP_OK) {
            credentials_saved = true;
        }
    }

    nvs_close(nvs_handle);
    return ret;
}

esp_err_t wifi_manager_load_credentials(char *ssid, char *password)
{
    if (ssid == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (ret != ESP_OK) {
        return ret;
    }

    size_t required_size = 33;
    ret = nvs_get_str(nvs_handle, NVS_KEY_SSID, ssid, &required_size);
    
    if (ret == ESP_OK && password != NULL) {
        required_size = 65;
        ret = nvs_get_str(nvs_handle, NVS_KEY_PASSWORD, password, &required_size);
        if (ret == ESP_ERR_NVS_NOT_FOUND) {
            password[0] = '\0';  // Empty password
            ret = ESP_OK;
        }
    }

    nvs_close(nvs_handle);
    return ret;
}

esp_err_t wifi_manager_clear_credentials(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = nvs_erase_key(nvs_handle, NVS_KEY_SSID);
    if (ret == ESP_OK) {
        nvs_erase_key(nvs_handle, NVS_KEY_PASSWORD);
        nvs_commit(nvs_handle);
        credentials_saved = false;
    }

    nvs_close(nvs_handle);
    return ret;
}

