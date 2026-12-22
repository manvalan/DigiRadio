# Shell of the services (chapter 10): the adapters of their ports to the
# board.
idf_component_register(SRCS "src/nvs_services_store.cpp"
                            "src/locked_playback_memory.cpp"
                            "src/nvs_legacy_stations.cpp"
                            "src/station_reloader.cpp"
                            "src/sntp_time_source.cpp"
                            "src/sntp_delivery.cpp"
                            "src/ntp_server_name.cpp"
                            "src/sntp_settings.cpp"
                            "src/idf_sntp_api.cpp"
                            "src/clock_health_part.cpp"
                            "src/dab_time_source.cpp"
                            "src/clock_periodic.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES services boot_core boot_shell core radio_core
                       PRIV_REQUIRES esp_netif lwip)
