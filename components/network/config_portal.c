/**
 * @file config_portal.c
 * @brief Configuration portal web server (Phase 1 only)
 */

#include "config_portal.h"
#include "wifi_manager.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "CONFIG_PORTAL";
static httpd_handle_t server_handle = NULL;

// HTML page for configuration
static const char *config_page_html = 
"<!DOCTYPE html>"
"<html><head>"
"<meta name='viewport' content='width=device-width, initial-scale=1'>"
"<title>Aquaponics WiFi Configuration</title>"
"<style>"
"body{font-family:Arial,sans-serif;max-width:600px;margin:50px auto;padding:20px;background:#f5f5f5;}"
"h1{color:#333;text-align:center;}"
".form-group{margin:15px 0;}"
"label{display:block;margin-bottom:5px;font-weight:bold;color:#555;}"
"select,input[type='text'],input[type='password']{width:100%;padding:10px;border:1px solid #ddd;border-radius:4px;font-size:16px;box-sizing:border-box;}"
"button{width:100%;padding:12px;background:#4CAF50;color:white;border:none;border-radius:4px;font-size:16px;cursor:pointer;margin-top:10px;}"
"button:hover{background:#45a049;}"
".status{text-align:center;margin:20px 0;padding:10px;border-radius:4px;}"
".success{background:#d4edda;color:#155724;border:1px solid #c3e6cb;}"
".error{background:#f8d7da;color:#721c24;border:1px solid #f5c6cb;}"
"</style>"
"<script>"
"function scanWiFi(){"
"  fetch('/api/scan').then(r=>r.json()).then(data=>{"
"    const select=document.getElementById('ssid');"
"    select.innerHTML='<option value=\"\">Select network...</option>';"
"    data.networks.forEach(net=>{"
"      const opt=document.createElement('option');"
"      opt.value=net.ssid;"
"      opt.text=net.ssid+' ('+net.rssi+' dBm)';"
"      select.appendChild(opt);"
"    });"
"  });"
"}"
"function saveConfig(){"
"  const ssid=document.getElementById('ssid').value;"
"  const password=document.getElementById('password').value;"
"  const hostname=document.getElementById('hostname').value;"
"  if(!ssid){alert('Please select a WiFi network');return;}"
"  fetch('/api/save',{"
"    method:'POST',"
"    headers:{'Content-Type':'application/x-www-form-urlencoded'},"
"    body:'ssid='+encodeURIComponent(ssid)+'&password='+encodeURIComponent(password)+'&hostname='+encodeURIComponent(hostname)"
"  }).then(r=>r.json()).then(data=>{"
"    if(data.status==='saved'){"
"      document.getElementById('status').innerHTML='<div class=\"status success\">Credentials saved! Device will reboot...</div>';"
"      setTimeout(()=>window.location.reload(),2000);"
"    }else{alert('Error: '+data.message);}"
"  });"
"}"
"window.onload=function(){scanWiFi();setInterval(scanWiFi,5000);};"
"</script>"
"</head><body>"
"<h1>🌱 Aquaponics WiFi Setup</h1>"
"<div id='status'></div>"
"<div class='form-group'>"
"<label>WiFi Network:</label>"
"<select id='ssid'></select>"
"<button onclick='scanWiFi()'>Refresh Networks</button>"
"</div>"
"<div class='form-group'>"
"<label>Password:</label>"
"<input type='password' id='password' placeholder='WiFi password (if required)'>"
"</div>"
"<div class='form-group'>"
"<label>Device Hostname (optional):</label>"
"<input type='text' id='hostname' placeholder='aquaponics'>"
"</div>"
"<button onclick='saveConfig()'>Save & Reboot</button>"
"</body></html>";

// API: WiFi scan
static esp_err_t api_scan(httpd_req_t *req)
{
    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = false,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time = {
            .active = {
                .min = 100,
                .max = 300
            }
        }
    };

    esp_err_t ret = esp_wifi_scan_start(&scan_config, true);
    if (ret != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Scan failed");
        return ESP_FAIL;
    }

    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);

    wifi_ap_record_t *ap_list = malloc(sizeof(wifi_ap_record_t) * ap_count);
    if (ap_list == NULL) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Memory error");
        return ESP_FAIL;
    }

    esp_wifi_scan_get_ap_records(&ap_count, ap_list);

    // Build JSON response
    char *json = malloc(2048);
    if (json == NULL) {
        free(ap_list);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Memory error");
        return ESP_FAIL;
    }

    strcpy(json, "{\"networks\":[");
    for (int i = 0; i < ap_count; i++) {
        if (i > 0) strcat(json, ",");
        char entry[256];
        snprintf(entry, sizeof(entry),
                "{\"ssid\":\"%s\",\"rssi\":%d,\"channel\":%d,\"auth\":%d}",
                ap_list[i].ssid, ap_list[i].rssi, ap_list[i].primary, ap_list[i].authmode);
        strcat(json, entry);
    }
    strcat(json, "]}");

    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);

    free(json);
    free(ap_list);
    return ESP_OK;
}

// API: Save configuration
static esp_err_t api_save(httpd_req_t *req)
{
    char content[256];
    int ret = httpd_req_recv(req, content, sizeof(content) - 1);
    if (ret <= 0) {
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    content[ret] = '\0';

    // Parse form data
    char ssid[64] = {0};
    char password[64] = {0};
    char hostname[32] = {0};

    // Simple parsing (for production, use proper URL decoding)
    char *ssid_ptr = strstr(content, "ssid=");
    char *pwd_ptr = strstr(content, "password=");
    char *host_ptr = strstr(content, "hostname=");

    if (ssid_ptr) {
        ssid_ptr += 5;
        char *amp = strchr(ssid_ptr, '&');
        if (amp) {
            size_t len = amp - ssid_ptr;
            if (len >= sizeof(ssid)) len = sizeof(ssid) - 1;
            strncpy(ssid, ssid_ptr, len);
            ssid[len] = '\0';
        } else {
            strncpy(ssid, ssid_ptr, sizeof(ssid) - 1);
        }
    }

    if (pwd_ptr) {
        pwd_ptr += 9;
        char *amp = strchr(pwd_ptr, '&');
        if (amp) {
            size_t len = amp - pwd_ptr;
            if (len >= sizeof(password)) len = sizeof(password) - 1;
            strncpy(password, pwd_ptr, len);
            password[len] = '\0';
        } else {
            strncpy(password, pwd_ptr, sizeof(password) - 1);
        }
    }

    if (host_ptr) {
        host_ptr += 9;
        strncpy(hostname, host_ptr, sizeof(hostname) - 1);
    }

    // URL decode (simplified)
    // TODO: Implement proper URL decoding

    // Save credentials
    esp_err_t err = wifi_manager_save_credentials(ssid, password);
    if (err != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Save failed");
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"status\":\"saved\",\"message\":\"Credentials saved. Device will reboot.\"}");

    // Reboot after a short delay
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();

    return ESP_OK;
}

// Handler for root and config page
static esp_err_t config_page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, config_page_html, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t config_portal_init(void)
{
    ESP_LOGI(TAG, "Config portal initialized");
    return ESP_OK;
}

esp_err_t config_portal_start(void)
{
    if (server_handle != NULL) {
        ESP_LOGW(TAG, "Config portal already running");
        return ESP_OK;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 8;

    if (httpd_start(&server_handle, &config) == ESP_OK) {
        // Root page
        httpd_uri_t root_uri = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = config_page_handler,
        };
        httpd_register_uri_handler(server_handle, &root_uri);

        // API: Scan WiFi
        httpd_uri_t scan_uri = {
            .uri = "/api/scan",
            .method = HTTP_GET,
            .handler = api_scan,
        };
        httpd_register_uri_handler(server_handle, &scan_uri);

        // API: Save config
        httpd_uri_t save_uri = {
            .uri = "/api/save",
            .method = HTTP_POST,
            .handler = api_save,
        };
        httpd_register_uri_handler(server_handle, &save_uri);

        ESP_LOGI(TAG, "Config portal started on port 80");
        return ESP_OK;
    }

    return ESP_FAIL;
}

esp_err_t config_portal_stop(void)
{
    if (server_handle == NULL) {
        return ESP_OK;
    }

    httpd_stop(server_handle);
    server_handle = NULL;
    ESP_LOGI(TAG, "Config portal stopped");
    return ESP_OK;
}

