# The trial image of the Si4684 settings: the /api/trial/ routes and the
# writes of single properties, in RAM only. It is never released. A trial
# build sets both
#     -DDIGIRADIO_TEST_BUILD=ON
#     -DDIGIRADIO_TRIAL_RADIO=ON
# and its version is the one of version.txt with "-prova" after it, which
# no manifest may carry. A build without DIGIRADIO_TEST_BUILD, as every
# release is, refuses the trial option.
set(DIGIRADIO_TRIAL_SUFFIX "-prova")

function(digiradio_check_trial trial test_build)
    if(NOT trial)
        return()
    endif()
    if(NOT test_build)
        message(FATAL_ERROR "DIGIRADIO_TRIAL_RADIO is refused unless "
            "DIGIRADIO_TEST_BUILD=ON: a release never carries the trial "
            "radio")
    endif()
    message(WARNING "TRIAL BUILD: /api/trial/ routes of the Si4684. "
        "Never release this image.")
endfunction()

# The version of the image: the base one, or the base one and the suffix of
# the trial.
function(digiradio_trial_version base trial out)
    if(trial)
        set(${out} "${base}${DIGIRADIO_TRIAL_SUFFIX}" PARENT_SCOPE)
    else()
        set(${out} "${base}" PARENT_SCOPE)
    endif()
endfunction()

# cmake -DTRIAL=<ON|OFF> -DTEST_BUILD=<ON|OFF> [-DBASE=v -DEXPECT=v]
#     -P trial_build.cmake checks a pair, and the version when asked.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    digiradio_check_trial("${TRIAL}" "${TEST_BUILD}")
    if(DEFINED EXPECT)
        digiradio_trial_version("${BASE}" "${TRIAL}" version)
        if(NOT version STREQUAL EXPECT)
            message(FATAL_ERROR "version '${version}' != '${EXPECT}'")
        endif()
    endif()
endif()
