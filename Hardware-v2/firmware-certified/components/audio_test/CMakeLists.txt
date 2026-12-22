# The audio test on request: what is played, measured, judged and put back.
# It reaches the DSP, the tuner, the Bluetooth module and the I2S only
# through their ports.
idf_component_register(SRCS
    "src/verdict.cpp"
    "src/radio_line.cpp"
    "src/bt_line.cpp"
    "src/esp32_lines.cpp"
    "src/toslink_line.cpp"
    "src/runner.cpp"
    "src/restore_guard.cpp"
    "src/job.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core dsp_core services radio_api bt1058 audio_io)
