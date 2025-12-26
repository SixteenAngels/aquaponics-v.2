idf_component_register(
    SRCS 
        "app_main.c"
        "system_init.c"
    INCLUDE_DIRS 
        "."
    REQUIRES 
        driver
        nvs_flash
        esp_http_server
        esp_https_ota
        spiffs
        freertos
        esp_timer
        esp_wifi
        esp_netif
        
)

