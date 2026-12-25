idf_component_register(SRCS "src/api_server.cpp" "src/mdns_announcer.cpp" "src/idf_mdns_api.cpp" "src/long_route.cpp" "src/slide_route.cpp" "src/long_worker_task.cpp" "src/idf_work_signal.cpp" "src/static_page_route.cpp" "src/idf_board_page.cpp" "src/page_tag.cpp" "src/page_envelope.cpp" "src/double_buffered_page.cpp" "src/page_source_cell.cpp" INCLUDE_DIRS "include" REQUIRES core net_api boot_core boot_shell commands mdns freertos EMBED_FILES "www/index.html.gz")

# GET /update, GET /setup and the radio page: each page is packed by the
# build from the file that www/build_page.js wrote.
foreach(page update setup radio)
    set(packed "${CMAKE_CURRENT_BINARY_DIR}/${page}.html.gz")
    add_custom_command(OUTPUT "${packed}"
        COMMAND "${CMAKE_COMMAND}"
            "-DPAGE=${COMPONENT_DIR}/www/${page}.html" "-DPACKED=${packed}"
            -P "${COMPONENT_DIR}/gzip_page.cmake"
        DEPENDS "${COMPONENT_DIR}/www/${page}.html"
            "${COMPONENT_DIR}/gzip_page.cmake"
        VERBATIM)
    add_custom_target(${page}_page_gz DEPENDS "${packed}")
    target_add_binary_data(${COMPONENT_LIB} "${packed}" BINARY
        DEPENDS ${page}_page_gz)
endforeach()
