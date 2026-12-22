# Shell of the services (chapter 10): the adapters of their ports to the
# board.
idf_component_register(SRCS "src/nvs_services_store.cpp"
                            "src/nvs_legacy_stations.cpp"
                            "src/station_reloader.cpp"
                            "src/locked_playback_memory.cpp"
                            "src/locked_station_store.cpp"
                            "src/sntp_time_source.cpp"
                            "src/sntp_delivery.cpp"
                            "src/ntp_server_name.cpp"
                            "src/sntp_settings.cpp"
                            "src/idf_sntp_api.cpp"
                            "src/clock_health_part.cpp"
                            "src/dab_time_source.cpp"
                            "src/clock_periodic.cpp"
                            "src/profile_ticker.cpp"
                            "src/profile_health_section.cpp"
                            "src/sleep_health_part.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES services core boot_core boot_shell radio_core
                       PRIV_REQUIRES esp_netif lwip)
