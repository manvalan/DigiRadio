# Services of the radio (chapter 10): stations, playback memory, source
# selection. Pure C++; the NVS adapter lives in services_shell.
set(srcs)

# Stations and presets (10.1-10.4).
list(APPEND srcs "src/station.cpp" "src/station_list.cpp"
     "src/station_blob_codec.cpp"
     "src/station_store.cpp"
     "src/tune_target_codec.cpp" "src/station_index.cpp")

# Playback memory (10.5-10.6).
list(APPEND srcs "src/playback_state.cpp"
     "src/playback_codec.cpp"
     "src/playback_memory.cpp"
     "src/last_station_memory.cpp"
     "src/playback_resume.cpp"
     "src/resume_ramp.cpp"
     "src/stored_volume.cpp")

# Source selection (10.7).
list(APPEND srcs "src/source_selector.cpp"
     "src/output_gate.cpp"
     "src/switch_policy.cpp"
     "src/route_keeper.cpp"
     "src/source_selectability.cpp")

# Alarms (10.11-10.12).
list(APPEND srcs "src/alarm.cpp"
     "src/alarm_schedule.cpp"
     "src/alarm_schedule_codec.cpp"
     "src/alarm_ramp.cpp"
     "src/alarm_local_time.cpp"
     "src/alarm_journal.cpp"
     "src/alarm_trigger.cpp"
     "src/alarm_journal_codec.cpp"
     "src/alarm_journal_store.cpp"
     "src/alarm_store.cpp"
     "src/alarm_wake_arrival.cpp"
     "src/alarm_wake_opening.cpp"
     "src/alarm_wake_station.cpp"
     "src/alarm_wake_closing.cpp"
     "src/alarm_wake_sequence.cpp"
     "src/alarm_session.cpp"
     "src/alarm_ringer.cpp"
     "src/alarm_runner.cpp")

# Clock and sleep timer (10.10, 10.13).
list(APPEND srcs "src/rome_time.cpp"
     "src/clock.cpp"
     "src/sync_policy.cpp"
     "src/time_sync.cpp"
     "src/sleep_timer.cpp"
     "src/sleep_fade.cpp"
     "src/sleep_output.cpp"
     "src/sleep_desk.cpp"
     "src/sleep_runner.cpp")

# Migration of the legacy station list (10.8-P1).
list(APPEND srcs "src/utf8_text.cpp" "src/legacy_text.cpp" "src/legacy_station_json.cpp" "src/legacy_stations_codec.cpp" "src/legacy_station_reader.cpp" "src/legacy_list_split.cpp" "src/station_migration.cpp")

# Sound profiles (10.14).
list(APPEND srcs "src/profiled_source.cpp"
     "src/profile_set.cpp"
     "src/profile_codec.cpp"
     "src/profile_book.cpp"
     "src/profile_applier.cpp"
     "src/profile_patch.cpp"
     "src/profile_editing.cpp")

idf_component_register(SRCS ${srcs} INCLUDE_DIRS "include"
                       REQUIRES core radio_core)
