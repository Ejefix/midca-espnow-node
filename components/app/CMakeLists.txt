idf_component_register(
    SRCS "src/app.cpp"
    INCLUDE_DIRS "include"
    REQUIRES
        ed25519
        espnow
        led
        button
        esp_hw_support
        freertos
)
