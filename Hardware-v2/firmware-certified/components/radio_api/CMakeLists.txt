# The radio as the tuner port of the HTTP layer. The port of POWER_UP and
# of the injection is built only in the trial image.
set(radio_api_trial_sources "")
if(DIGIRADIO_TRIAL_RADIO)
    set(radio_api_trial_sources "src/trial_boot_adapter.cpp")
endif()

idf_component_register(
    SRCS ${radio_api_trial_sources} "src/port_failure_map.cpp" "src/tuner_view_map.cpp"
         "src/tuner_control_adapter.cpp" "src/scan_call.cpp"
         "src/scan_view_map.cpp" "src/radio_scan_adapter.cpp"
         "src/xtal_diag.cpp"
         "src/calibration_map.cpp" "src/calibration_control_adapter.cpp"
         "src/crystal_proposal_memory.cpp"
         "src/af_follow_adapter.cpp"
         "src/signal_meter_adapter.cpp"
         "src/slide_store_adapter.cpp"
         "src/trial_control_adapter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core net_api)
