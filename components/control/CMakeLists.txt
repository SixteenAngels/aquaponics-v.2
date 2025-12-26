idf_component_register(
    SRCS
        "control.c"
        "failsafe.c"
        "rules_engine.c"
        "scheduler.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        freertos
        esp_timer
        relay
        motor
        buzzer
)

