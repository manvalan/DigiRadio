# The U3 diagnostic image: compiled into main only with
# -DDIGIRADIO_U3_PROBE_IMAGE=ON. Never released.
set(_dir "${CMAKE_CURRENT_LIST_DIR}")
target_sources(${COMPONENT_LIB} PRIVATE
    "${_dir}/pad_state.cpp" "${_dir}/spi_probe.cpp" "${_dir}/probe_run.cpp"
    "${_dir}/probe_section.cpp" "${_dir}/probe_hook.cpp")
target_include_directories(${COMPONENT_LIB} PRIVATE "${_dir}")
target_link_libraries(${COMPONENT_LIB} PRIVATE idf::esp_driver_spi
    idf::esp_driver_gpio idf::esp_hal_gpio idf::esp_rom)
foreach(_symbol
        _ZN8firmware10startAudioERNS_5BoardE
        _ZN4boot14HealthSections6createESt4spanIKPKNS_14IHealthSectionELj4294967295EE)
    target_link_libraries(${COMPONENT_LIB} INTERFACE
        "-Wl,--wrap=${_symbol}")
endforeach()
message(WARNING "U3 PROBE IMAGE: diagnostic only, never release it.")
