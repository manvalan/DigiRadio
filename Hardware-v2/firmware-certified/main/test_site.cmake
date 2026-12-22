# The release site of an emulator test build. With DIGIRADIO_TEST_SITE_URL
# empty, the default, the radio reads the manifest only at its production URL
# (api::kManifestUrl). A test build sets both
#     -DDIGIRADIO_TEST_BUILD=ON
#     -DDIGIRADIO_TEST_SITE_URL=https://<test host>/<path>/manifest.json
# and the radio reads the manifest there instead. The certificate is still
# verified: the test host needs one the bundle of ESP-IDF accepts. A build
# with the URL set must never be released.
function(digiradio_check_test_site url test_build)
    if(url STREQUAL "")
        return()
    endif()
    if(NOT test_build)
        message(FATAL_ERROR "DIGIRADIO_TEST_SITE_URL is refused unless "
            "DIGIRADIO_TEST_BUILD=ON: a release reads only the real site")
    endif()
    if(NOT url MATCHES "^https://")
        message(FATAL_ERROR "DIGIRADIO_TEST_SITE_URL must start with https://")
    endif()
    message(WARNING "TEST BUILD: the release manifest is read from ${url}. "
        "Never release this image.")
endfunction()

# cmake -DURL=<url> -DTEST_BUILD=<ON|OFF> -P test_site.cmake checks a pair.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    digiradio_check_test_site("${URL}" "${TEST_BUILD}")
endif()
