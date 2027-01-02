# The BLE trial image (elementi/ble-manutenzione-solo-senza-wifi.md, A4-A6).
# -DDIGIRADIO_TRIAL_BLE=ON builds an image that is never released: it adds
# the switch of the maintenance BLE on /api/trial/ble-maint, never confirms
# itself and calls itself "<version.txt>-prova-ble". It is refused unless
#     -DDIGIRADIO_TEST_BUILD=ON
# is given too, like the test site (main/test_site.cmake).
function(digiradio_check_trial_ble trial test_build)
    if(NOT trial)
        return()
    endif()
    if(NOT test_build)
        message(FATAL_ERROR "DIGIRADIO_TRIAL_BLE is refused unless "
            "DIGIRADIO_TEST_BUILD=ON: a release has no BLE switch")
    endif()
    message(WARNING "TRIAL BUILD: BLE switch on, no self-confirmation. "
        "Never release this image.")
endfunction()

# Version of the trial image: the one of version.txt, marked as a trial.
function(digiradio_trial_version version_file out)
    file(STRINGS "${version_file}" version LIMIT_COUNT 1)
    set(${out} "${version}-prova-ble" PARENT_SCOPE)
endfunction()

# cmake -DTRIAL=<ON|OFF> -DTEST_BUILD=<ON|OFF> -P TrialBle.cmake checks a pair.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    digiradio_check_trial_ble("${TRIAL}" "${TEST_BUILD}")
endif()
