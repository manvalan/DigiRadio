idf_component_register(
    SRCS "src/esp_i2s_link.cpp" "src/idf_i2s_channel_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES audio_io esp_driver_i2s)
