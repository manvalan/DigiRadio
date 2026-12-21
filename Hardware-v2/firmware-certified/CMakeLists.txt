# DigiRadio v2 certified firmware: every source must match its certificate
# or the build stops (uses-certifier check runs before any target).
cmake_minimum_required(VERSION 3.22)

include(cmake/FetchRules.cmake)
uses_rules_fetch("${CMAKE_SOURCE_DIR}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(digiradio_certified)
idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++23" APPEND)

execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(MIN_LEVEL gold)
