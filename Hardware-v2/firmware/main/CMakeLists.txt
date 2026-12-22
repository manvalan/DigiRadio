# Sources without board differences come from the v1 firmware, and so do the
# headers: hardware_bootstrap.hpp and esp32_i2s_sink.hpp are the same interface.
set(V1_MAIN "${CMAKE_CURRENT_LIST_DIR}/../../../Software/main")

# The store filler is a program of its own (its app_main is in
# store_filler.cpp): none of the code that writes U7, U14 or the DSP EEPROM, or
# that enables the analog side or confirms an OTA, is even compiled into it.
# CONFIG_* is not defined during the early requirements scan, so only the
# source list depends on it.
if(CONFIG_DIGIRADIO_STORE_FILLER)
    set(MAIN_SRCS "store_filler.cpp" "store_filler_net.cpp")
else()
    set(MAIN_SRCS
        "main.cpp"
        "board_v2.cpp"
        "hardware_bootstrap.cpp"
        "esp32_i2s_sink.cpp"
        "power_monitor.cpp"
        "safe_mode.cpp"
        "sigma_bridge.cpp"
        "dsp_features.cpp"
        "diag_api.cpp"
        "recovery.cpp"
        "${V1_MAIN}/web_radio_stream.cpp"
        "${V1_MAIN}/web_radio_fetch.cpp"
        "${V1_MAIN}/audio_routing.cpp"
        "${V1_MAIN}/phone_pcm_server.cpp"
        "${V1_MAIN}/system_diag.cpp"
        "${V1_MAIN}/phone_stream.cpp"
        "${V1_MAIN}/antenna_calibration.cpp"
        "${V1_MAIN}/alarm_clock.cpp"
        "${V1_MAIN}/dab_slideshow.cpp")
endif()

idf_component_register(
    SRCS ${MAIN_SRCS}
    INCLUDE_DIRS "." "${V1_MAIN}"
    REQUIRES core net secure_store adau1452 si4684 tuner audio bt1035 bluetooth station integration ota eeprom24aa webradio esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_driver_spi esp_driver_pcnt
    PRIV_REQUIRES esp_wifi esp_http_server esp_event esp_timer esp_netif nvs_flash esp_http_client mbedtls app_update lwip mdns esp_partition spi_flash bt esp_app_format joltwallet__littlefs
)
