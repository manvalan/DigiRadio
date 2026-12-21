# Shell of the services (chapter 10): the adapters of their ports to the
# board.
idf_component_register(SRCS "src/nvs_services_store.cpp"
                            "src/nvs_legacy_stations.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES services boot_shell)
