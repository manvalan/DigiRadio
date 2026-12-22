idf_component_register(SRCS "src/identity.cpp" "src/firmware_version.cpp"
                            "src/crc32.cpp" "src/little_endian.cpp"
                            "src/eq_stage.cpp" "src/sound_profile.cpp"
                            "src/json/token.cpp"
                            "src/json/number.cpp" "src/json/recognize.cpp"
                            "src/json/utf8.cpp" "src/json/escape.cpp"
                            "src/json/string.cpp" "src/json/value_scanner.cpp"
                            "src/json/names.cpp"
                       INCLUDE_DIRS "include")
