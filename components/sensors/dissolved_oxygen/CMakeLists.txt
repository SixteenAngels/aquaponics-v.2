idf_component_register(
    SRCS "do_sensor.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_adc_cal freertos
)

