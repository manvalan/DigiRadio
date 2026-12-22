idf_component_register(SRCS "src/api_server.cpp" "src/mdns_announcer.cpp" "src/idf_mdns_api.cpp" "src/long_route.cpp" "src/slide_route.cpp" "src/long_worker_task.cpp" "src/idf_work_signal.cpp" "src/static_page_route.cpp" "src/idf_board_page.cpp" INCLUDE_DIRS "include" REQUIRES net_api boot_core boot_shell commands mdns freertos EMBED_FILES "www/index.html.gz")

# GET /update: the page is packed by the build from its source.
set(update_page "${CMAKE_CURRENT_BINARY_DIR}/update.html.gz")
add_custom_command(OUTPUT "${update_page}"
    COMMAND "${CMAKE_COMMAND}"
        "-DPAGE=${COMPONENT_DIR}/www/update.html" "-DPACKED=${update_page}"
        -P "${COMPONENT_DIR}/gzip_page.cmake"
    DEPENDS "${COMPONENT_DIR}/www/update.html"
        "${COMPONENT_DIR}/gzip_page.cmake"
    VERBATIM)
add_custom_target(update_page_gz DEPENDS "${update_page}")
target_add_binary_data(${COMPONENT_LIB} "${update_page}" BINARY
    DEPENDS update_page_gz)
