idf_component_register(
    SRCS "app_main.cpp" "network.cpp" "status_server.cpp" "download.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_wifi esp_netif esp_event nvs_flash esp_http_server
        esp_https_ota esp_http_client mbedtls mdns
        bootloader_support)

# esp_https_ota.h of IDF v6.1 includes a header of bootloader_support that the
# component does not require itself.
# No route calls the download yet. It is named as a root of the link, so
# that the image measured here already carries esp_https_ota and TLS.
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u recoveryDownload")
