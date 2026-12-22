# Composition of the services (10.9): order of the start-up loads, the works
# of the one services loop, the adapters between the ports of the services
# and their parts of the health card. Pure C++, tested on the host.
set(srcs)

# Start-up loads (10.9-N2).
list(APPEND srcs "src/station_load_watch.cpp" "src/services_boot.cpp")

# Adapters between the ports of the services (10.9-N3).
list(APPEND srcs "src/analog_cycle_view.cpp" "src/chosen_volume_view.cpp"
     "src/selector_resume.cpp" "src/standby_ledger.cpp")

# Works of the one services loop (10.9-N3).
list(APPEND srcs "src/playback_write_job.cpp" "src/resume_job.cpp"
     "src/source_sync_job.cpp")

idf_component_register(SRCS ${srcs} INCLUDE_DIRS "include"
                       REQUIRES services services_shell core boot_core)
