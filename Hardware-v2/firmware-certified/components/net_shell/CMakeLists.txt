idf_component_register(SRCS "src/api_server.cpp" "src/mdns_announcer.cpp" "src/idf_mdns_api.cpp" INCLUDE_DIRS "include" REQUIRES net_api boot_core boot_shell commands mdns)
