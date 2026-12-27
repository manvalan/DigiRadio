# The logic of the streams (web radio and audio of the phone). Pure C++;
# the adapters to IDF live in stream_shell.
idf_component_register(
    SRCS "src/ascii_text.cpp" "src/stream_url.cpp" "src/stream_title.cpp"
         "src/stream_values.cpp" "src/stream_names.cpp"
         "src/playlist_text.cpp" "src/content_classifier.cpp"
         "src/playlist_resolver.cpp" "src/icy_demux.cpp"
         "src/byte_ring.cpp" "src/start_gate.cpp"
         "src/resampler.cpp" "src/drift_trim.cpp"
         "src/reconnect_schedule.cpp" "src/stream_state_machine.cpp"
         "src/stream_priority.cpp" "src/phone_pcm_framer.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core services)
