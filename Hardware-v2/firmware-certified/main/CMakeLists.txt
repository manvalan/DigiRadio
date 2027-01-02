# Built only in the BLE trial image (cmake/TrialBle.cmake).
set(main_trial_srcs)
if(DIGIRADIO_TRIAL_BLE)
    list(APPEND main_trial_srcs "trial_ble_side.cpp")
endif()
idf_component_register(
    SRCS ${main_trial_srcs}
        "app_main.cpp"
        "wiring.cpp" "health_wiring.cpp"
        "roaming_side.cpp"
        "maintenance_wiring.cpp"
        "confirmation_wiring.cpp"
        "platform_side.cpp"
        "radio_wiring.cpp" "radio_stores.cpp" "radio_extra_member.cpp"
        "audio_wiring.cpp"
        "services_wiring.cpp"
        "listener_wiring.cpp"
        "diag_wiring.cpp"
        "bt_wiring.cpp"
        "bt_speaker_side.cpp"
        "api_wiring.cpp"
        "battery_routes.cpp"
        "electrical_route.cpp"
        "u3_wiring.cpp" "fs_wiring.cpp" "listen_side.cpp" "sleep_side.cpp"
        "power_stores.cpp"
        "system_routes.cpp"
        "station_routes.cpp"
        "station_ports.cpp"
        "upkeep_wiring.cpp"
        "recovery_wiring.cpp"
        "board_password_stores.cpp"
        "setup_ap_wiring.cpp" "saved_network_side.cpp"
        "usb_side.cpp" "access_wiring.cpp"
    INCLUDE_DIRS "."
    REQUIRES core boot_core boot_shell ble_maint ble_shell commands diag_core composition platform_core platform_shell diag_board diag_radio analog_views radio_shell radio_health dsp_core dsp_shell dsp_ports bt1058 bt_api net_api net_shell diag_api power_core power_shell storage_core storage_shell storage_health services services_shell services_compose
        setup_ap setup_ap_shell button_core
        recovery_core recovery_shell usb_core usb_shell)

# The test site of the emulator: see test_site.cmake.
option(DIGIRADIO_TEST_BUILD "Emulator test build, never released" OFF)
set(DIGIRADIO_TEST_SITE_URL "" CACHE STRING
    "Manifest URL of an emulator test build; empty in every release")
include("${CMAKE_CURRENT_LIST_DIR}/test_site.cmake")
digiradio_check_test_site("${DIGIRADIO_TEST_SITE_URL}"
    "${DIGIRADIO_TEST_BUILD}")
if(NOT DIGIRADIO_TEST_SITE_URL STREQUAL "")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        "DIGIRADIO_TEST_SITE_URL=\"${DIGIRADIO_TEST_SITE_URL}\"")
endif()
