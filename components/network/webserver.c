/**
 * @file webserver.c
 * @brief HTTP web server
 */

#include "webserver.h"
#include "control.h"
#include "relay.h"
#include "config.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "esp_spiffs.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "WEBSERVER";
static httpd_handle_t server_handle = NULL;

// JSON response helper
static esp_err_t send_json_response(httpd_req_t *req, const char *json)
{
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

// API: Get system state
static esp_err_t api_get_state(httpd_req_t *req)
{
    system_state_t state;
    control_get_state(&state);

    char json[1024];
    snprintf(json, sizeof(json),
        "{"
        "\"sensors\":{"
        "\"water_temp\":%.2f,"
        "\"ph\":%.2f,"
        "\"tds\":%.2f,"
        "\"turbidity\":%.2f,"
        "\"do_mg_l\":%.2f,"
        "\"do_percent\":%.2f,"
        "\"ec\":%.2f,"
        "\"water_level\":%.2f,"
        "\"air_temp\":%.2f,"
        "\"air_humidity\":%.2f,"
        "\"valid\":%s"
        "},"
        "\"actuators\":{"
        "\"pump\":%s,"
        "\"air_pump\":%s,"
        "\"light\":%s,"
        "\"heater\":%s"
        "},"
        "\"failsafe\":%s,"
        "\"uptime\":%lu"
        "}",
        state.sensors.water_temp,
        state.sensors.ph,
        state.sensors.tds,
        state.sensors.turbidity,
        state.sensors.do_mg_l,
        state.sensors.do_percent,
        state.sensors.ec,
        state.sensors.water_level,
        state.sensors.air_temp,
        state.sensors.air_humidity,
        state.sensors.sensors_valid ? "true" : "false",
        state.pump_running ? "true" : "false",
        state.air_pump_on ? "true" : "false",
        state.light_on ? "true" : "false",
        state.heater_on ? "true" : "false",
        state.failsafe_active ? "true" : "false",
        state.uptime_seconds
    );

    return send_json_response(req, json);
}

// API: Control relay
static esp_err_t api_control_relay(httpd_req_t *req)
{
    char content[128];
    int ret = httpd_req_recv(req, content, sizeof(content) - 1);
    if (ret <= 0) {
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    content[ret] = '\0';

    // Parse form data: relay=pump&state=on
    char relay[16] = {0}, state[8] = {0};
    char *relay_ptr = strstr(content, "relay=");
    char *state_ptr = strstr(content, "state=");
    
    if (relay_ptr == NULL || state_ptr == NULL) {
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }

    relay_ptr += 6; // Skip "relay="
    state_ptr += 6; // Skip "state="
    
    // Extract relay name
    char *amp = strchr(relay_ptr, '&');
    if (amp) {
        size_t len = amp - relay_ptr;
        if (len >= sizeof(relay)) len = sizeof(relay) - 1;
        strncpy(relay, relay_ptr, len);
        relay[len] = '\0';
    } else {
        strncpy(relay, relay_ptr, sizeof(relay) - 1);
    }

    // Extract state
    strncpy(state, state_ptr, sizeof(state) - 1);

    relay_id_t relay_id;
    if (strcmp(relay, "pump") == 0) relay_id = RELAY_PUMP;
    else if (strcmp(relay, "air") == 0) relay_id = RELAY_AIR;
    else if (strcmp(relay, "light") == 0) relay_id = RELAY_LIGHT;
    else if (strcmp(relay, "heater") == 0) relay_id = RELAY_HEATER;
    else {
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }

    bool relay_state = (strcmp(state, "on") == 0);
    relay_set(relay_id, relay_state);

    httpd_resp_sendstr(req, "{\"status\":\"ok\"}");
    return ESP_OK;
}

// Serve static files from SPIFFS
static esp_err_t serve_file(httpd_req_t *req, const char *path, const char *content_type)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, content_type);
    
    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (httpd_resp_send_chunk(req, buf, n) != ESP_OK) {
            fclose(f);
            return ESP_FAIL;
        }
    }
    fclose(f);
    httpd_resp_send_chunk(req, NULL, 0);
    return ESP_OK;
}

static esp_err_t get_handler(httpd_req_t *req)
{
    const char *uri = req->uri;
    
    if (strcmp(uri, "/") == 0 || strcmp(uri, "/index.html") == 0) {
        return serve_file(req, "/spiffs/index.html", "text/html");
    } else if (strcmp(uri, "/app.js") == 0) {
        return serve_file(req, "/spiffs/app.js", "application/javascript");
    } else if (strcmp(uri, "/style.css") == 0) {
        return serve_file(req, "/spiffs/style.css", "text/css");
    } else if (strcmp(uri, "/api/state") == 0) {
        return api_get_state(req);
    } else {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }
}

static esp_err_t post_handler(httpd_req_t *req)
{
    const char *uri = req->uri;
    
    if (strcmp(uri, "/api/control") == 0) {
        return api_control_relay(req);
    } else {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }
}

esp_err_t webserver_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = WEB_SERVER_PORT;
    config.max_uri_handlers = 8;

    if (httpd_start(&server_handle, &config) == ESP_OK) {
        httpd_uri_t get_uri = {
            .uri = "/*",
            .method = HTTP_GET,
            .handler = get_handler,
        };
        httpd_register_uri_handler(server_handle, &get_uri);

        httpd_uri_t post_uri = {
            .uri = "/api/*",
            .method = HTTP_POST,
            .handler = post_handler,
        };
        httpd_register_uri_handler(server_handle, &post_uri);

        ESP_LOGI(TAG, "Web server started on port %d", WEB_SERVER_PORT);
        return ESP_OK;
    }

    return ESP_FAIL;
}

