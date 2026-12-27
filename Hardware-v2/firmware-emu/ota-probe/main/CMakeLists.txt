idf_component_register(SRCS "main.c" REQUIRES app_update esp_https_ota esp_http_client esp_wifi nvs_flash esp_netif esp_event esp_psram)
if(DEFINED ENV{PROBE_VER})
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PROBE_VER="$ENV{PROBE_VER}")
endif()
