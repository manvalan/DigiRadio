# The logic of the streams (web radio and audio of the phone). Pure C++;
# the adapters to IDF live in stream_shell.
idf_component_register(
    SRCS "src/ascii_text.cpp" "src/stream_url.cpp" "src/stream_title.cpp"
         "src/stream_values.cpp" "src/stream_names.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core services)
