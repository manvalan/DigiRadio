# Adapters that let the services and the HTTP layer command the DSP task.
# They speak to it only through dsp_core's mailbox and snapshot.
idf_component_register(SRCS
    "src/audio_control_adapter.cpp"
    "src/bridge_health_section.cpp"
    "src/command_call.cpp"
    "src/dsp_diag_check.cpp"
    "src/dsp_sound.cpp"
    "src/dsp_words_reading.cpp"
    "src/factory_sound.cpp"
    "src/level_meters_adapter.cpp"
    "src/mute_adapter.cpp"
    "src/ota_update_activity.cpp"
    "src/profile_mapping.cpp"
    "src/routed_source_adapter.cpp"
    "src/sound_hold_adapter.cpp"
    "src/sound_profile_sink_adapter.cpp"
    "src/source_route_adapter.cpp"
    "src/source_sound_mapping.cpp"
    "src/stored_profile_adapter.cpp"
    "src/u14_control_adapter.cpp"
    "src/volume_adapter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core dsp_core services net_api boot_core diag_core)
