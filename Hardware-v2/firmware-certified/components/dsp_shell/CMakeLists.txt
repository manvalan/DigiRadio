# The DSP task on the board: its waits, clock, period and plan.
idf_component_register(SRCS "src/idf_dsp_delay.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core dsp_core radio_shell)
