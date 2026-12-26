# Size gate of the recovery image (decision D5 of recupero-snello.md).
# Run with: cmake -DBIN=<image> -DPARTITIONS=<csv> -P size_check.cmake
cmake_minimum_required(VERSION 3.22)

# The recovery lives in one of the two OTA slots; both have the same size.
set(RECOVERY_SLOT_NAME "ota_0")
# Hard ceiling, in percent of the slot: above it the build fails.
set(RECOVERY_CEILING_PERCENT 75)
# Goal, in bytes (1.5 MB): above it the build only says so.
set(RECOVERY_GOAL_BYTES 1500000)
set(PERCENT_SCALE 100)

file(STRINGS "${PARTITIONS}" _row REGEX "^${RECOVERY_SLOT_NAME},")
string(REGEX MATCHALL "0x[0-9a-fA-F]+" _numbers "${_row}")
list(LENGTH _numbers _count)
if(NOT _count EQUAL 2)
    message(FATAL_ERROR "no offset and size of ${RECOVERY_SLOT_NAME} "
        "in ${PARTITIONS}")
endif()
list(GET _numbers 1 _slot_hex)
math(EXPR _slot "${_slot_hex}")
math(EXPR _ceiling "${_slot} * ${RECOVERY_CEILING_PERCENT} / ${PERCENT_SCALE}")

file(SIZE "${BIN}" _size)
math(EXPR _percent "${_size} * ${PERCENT_SCALE} / ${_slot}")
message(STATUS "Recovery image: ${_size} bytes, ${_percent}% of the "
    "${_slot} byte slot (ceiling ${_ceiling}, goal ${RECOVERY_GOAL_BYTES})")
if(_size GREATER _ceiling)
    message(FATAL_ERROR "recovery image above ${RECOVERY_CEILING_PERCENT}% "
        "of its slot: stop and take it to the Architetto")
endif()
if(_size GREATER RECOVERY_GOAL_BYTES)
    message(WARNING "recovery image above the ${RECOVERY_GOAL_BYTES} byte goal")
endif()
