# Shell of the services (chapter 10): the adapters of their ports to the
# board.
idf_component_register(SRCS "src/nvs_services_store.cpp"
                            "src/locked_playback_memory.cpp"
                            "src/nvs_legacy_stations.cpp"
                            "src/station_reloader.cpp"
                            "src/profile_ticker.cpp"
                            "src/profile_health_section.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES services boot_core boot_shell)
