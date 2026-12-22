# The DSP task on the board: its waits, clock, period and plan.
idf_component_register(SRCS "src/dsp_task_plan.cpp"
    "src/dsp_periodic.cpp"
    "src/dsp_clock_adapter.cpp"
    "src/idf_dsp_delay.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core dsp_core boot_core boot_shell radio_shell)
