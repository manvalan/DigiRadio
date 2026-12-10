# Host unit tests for components/core (plain CMake + ctest)

cmake_minimum_required(VERSION 3.16)
project(digiradio_core_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

enable_testing()

set(CORE_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../src")

add_library(digiradio_core STATIC
    "${CORE_SRC_DIR}/FirmwareVersion.cpp"
    "${CORE_SRC_DIR}/HealthStatus.cpp"
    "${CORE_SRC_DIR}/HealthStatusJson.cpp"
    "${CORE_SRC_DIR}/Eui48.cpp"
    "${CORE_SRC_DIR}/DeviceIdentity.cpp"
    "${CORE_SRC_DIR}/Secret.cpp"
    "${CORE_SRC_DIR}/WifiSsid.cpp"
    "${CORE_SRC_DIR}/WifiCredentials.cpp"
    "${CORE_SRC_DIR}/WifiProvisionJson.cpp"
    "${CORE_SRC_DIR}/WifiScanJson.cpp"
    "${CORE_SRC_DIR}/EmbeddedBlobReader.cpp"
    "${CORE_SRC_DIR}/BlobStore.cpp"
    "${CORE_SRC_DIR}/TunerJson.cpp"
    "${CORE_SRC_DIR}/DspParamJson.cpp"
    "${CORE_SRC_DIR}/FrequencyKHz.cpp"
    "${CORE_SRC_DIR}/GainDb.cpp"
    "${CORE_SRC_DIR}/FrequencyHz.cpp"
    "${CORE_SRC_DIR}/EqBandIndex.cpp"
    "${CORE_SRC_DIR}/BiquadCoefficients.cpp"
    "${CORE_SRC_DIR}/BiquadDesign.cpp"
    "${CORE_SRC_DIR}/EqProfile.cpp"
    "${CORE_SRC_DIR}/EnhanceLevel.cpp"
    "${CORE_SRC_DIR}/AudioEnhancements.cpp"
    "${CORE_SRC_DIR}/AudioProfile.cpp"
    "${CORE_SRC_DIR}/AudioProfileJson.cpp"
    "${CORE_SRC_DIR}/Bt1035At.cpp"
    "${CORE_SRC_DIR}/StationName.cpp"
    "${CORE_SRC_DIR}/PresetSlot.cpp"
    "${CORE_SRC_DIR}/Station.cpp"
    "${CORE_SRC_DIR}/StationList.cpp"
    "${CORE_SRC_DIR}/StationListJson.cpp"
    "${CORE_SRC_DIR}/BluetoothJson.cpp"
    "${CORE_SRC_DIR}/BroadcastLabel.cpp"
    "${CORE_SRC_DIR}/RdsMetadataAccumulator.cpp"
    "${CORE_SRC_DIR}/DabDynamicLabelAccumulator.cpp"
    "${CORE_SRC_DIR}/DlsDecoder.cpp"
    "${CORE_SRC_DIR}/EbuLatin.cpp"
    "${CORE_SRC_DIR}/JsonText.cpp"
    "${CORE_SRC_DIR}/WebRadioBudget.cpp"
    "${CORE_SRC_DIR}/RadioSpectrum.cpp"
    "${CORE_SRC_DIR}/DabReturnPolicy.cpp"
    "${CORE_SRC_DIR}/MscDataGroup.cpp"
    "${CORE_SRC_DIR}/MotSlideAssembler.cpp"
    "${CORE_SRC_DIR}/DspProgram.cpp"
    "${CORE_SRC_DIR}/RegisterWrite.cpp"
    "${CORE_SRC_DIR}/DspProgramBlob.cpp"
    "${CORE_SRC_DIR}/OtaAppDescriptor.cpp"
    "${CORE_SRC_DIR}/WebRadioJson.cpp"
    "${CORE_SRC_DIR}/PowerStateJson.cpp"
    "${CORE_SRC_DIR}/AlternateFrequencyFollower.cpp"
    "${CORE_SRC_DIR}/AfFollowJson.cpp"
    "${CORE_SRC_DIR}/DabLinkage.cpp"
    "${CORE_SRC_DIR}/DabServiceFollower.cpp"
    "${CORE_SRC_DIR}/SignalQuality.cpp"
    "${CORE_SRC_DIR}/PcmResampler.cpp"
    "${CORE_SRC_DIR}/IcyStreamFilter.cpp"
    "${CORE_SRC_DIR}/AlarmSchedule.cpp"
    "${CORE_SRC_DIR}/AlarmJson.cpp"
    "${CORE_SRC_DIR}/SystemDiagnostics.cpp"
    "${CORE_SRC_DIR}/DspFeatures.cpp"
    "${CORE_SRC_DIR}/AudioPreset.cpp"
    "${CORE_SRC_DIR}/AudioPresetBank.cpp"
    "${CORE_SRC_DIR}/AudioPresetCodec.cpp"
    "${CORE_SRC_DIR}/AudioPresetJson.cpp"
)
target_include_directories(digiradio_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)

add_executable(dsp_program_blob_test dsp_program_blob_test.cpp)
target_link_libraries(dsp_program_blob_test PRIVATE digiradio_core)
add_test(NAME dsp_program_blob_test COMMAND dsp_program_blob_test)

add_executable(ota_app_descriptor_test ota_app_descriptor_test.cpp)
target_link_libraries(ota_app_descriptor_test PRIVATE digiradio_core)
add_test(NAME ota_app_descriptor_test COMMAND ota_app_descriptor_test)

add_executable(device_identity_test device_identity_test.cpp)
target_link_libraries(device_identity_test PRIVATE digiradio_core)
add_test(NAME device_identity_test COMMAND device_identity_test)

add_executable(health_status_test health_status_test.cpp)
target_link_libraries(health_status_test PRIVATE digiradio_core)
add_test(NAME health_status_test COMMAND health_status_test)

add_executable(wifi_provision_test wifi_provision_test.cpp)
target_link_libraries(wifi_provision_test PRIVATE digiradio_core)
add_test(NAME wifi_provision_test COMMAND wifi_provision_test)

add_executable(wifi_scan_test wifi_scan_test.cpp)
target_link_libraries(wifi_scan_test PRIVATE digiradio_core)
add_test(NAME wifi_scan_test COMMAND wifi_scan_test)

add_executable(embedded_blob_reader_test embedded_blob_reader_test.cpp)
target_link_libraries(embedded_blob_reader_test PRIVATE digiradio_core)
add_test(NAME embedded_blob_reader_test COMMAND embedded_blob_reader_test)

add_executable(tuner_json_test tuner_json_test.cpp)
target_link_libraries(tuner_json_test PRIVATE digiradio_core)
add_test(NAME tuner_json_test COMMAND tuner_json_test)

add_executable(dsp_param_json_test dsp_param_json_test.cpp)
target_link_libraries(dsp_param_json_test PRIVATE digiradio_core)
add_test(NAME dsp_param_json_test COMMAND dsp_param_json_test)

add_executable(bluetooth_json_test bluetooth_json_test.cpp)
target_link_libraries(bluetooth_json_test PRIVATE digiradio_core)
add_test(NAME bluetooth_json_test COMMAND bluetooth_json_test)

add_executable(frequency_khz_test frequency_khz_test.cpp)
target_link_libraries(frequency_khz_test PRIVATE digiradio_core)
add_test(NAME frequency_khz_test COMMAND frequency_khz_test)

add_executable(biquad_design_test biquad_design_test.cpp)
target_link_libraries(biquad_design_test PRIVATE digiradio_core)
add_test(NAME biquad_design_test COMMAND biquad_design_test)

add_executable(audio_profile_json_test audio_profile_json_test.cpp)
target_link_libraries(audio_profile_json_test PRIVATE digiradio_core)
add_test(NAME audio_profile_json_test COMMAND audio_profile_json_test)

add_executable(station_service_test station_service_test.cpp)
target_include_directories(station_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/host_stubs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/station/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/tuner/include"
)
target_sources(station_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/station/src/StationService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/tuner/src/TunerService.cpp"
)
target_link_libraries(station_service_test PRIVATE digiradio_core)
add_test(NAME station_service_test COMMAND station_service_test)

add_executable(station_list_test station_list_test.cpp)
target_link_libraries(station_list_test PRIVATE digiradio_core)
add_test(NAME station_list_test COMMAND station_list_test)

add_executable(bt1035_at_test bt1035_at_test.cpp)
target_link_libraries(bt1035_at_test PRIVATE digiradio_core)
add_test(NAME bt1035_at_test COMMAND bt1035_at_test)

add_executable(rds_metadata_accumulator_test rds_metadata_accumulator_test.cpp)
target_link_libraries(rds_metadata_accumulator_test PRIVATE digiradio_core)
add_test(NAME rds_metadata_accumulator_test COMMAND rds_metadata_accumulator_test)

add_executable(broadcast_metadata_test broadcast_metadata_test.cpp)
target_link_libraries(broadcast_metadata_test PRIVATE digiradio_core)
add_test(NAME broadcast_metadata_test COMMAND broadcast_metadata_test)

add_executable(web_radio_json_test web_radio_json_test.cpp)
target_link_libraries(web_radio_json_test PRIVATE digiradio_core)
add_test(NAME web_radio_json_test COMMAND web_radio_json_test)

add_executable(integration_service_test integration_service_test.cpp)
target_include_directories(integration_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/host_stubs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/integration/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/station/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/tuner/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/include"
)
target_sources(integration_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/integration/src/IntegrationService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/station/src/StationService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/tuner/src/TunerService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/src/AudioService.cpp"
)
target_link_libraries(integration_service_test PRIVATE digiradio_core)
add_test(NAME integration_service_test COMMAND integration_service_test)

add_executable(power_state_test power_state_test.cpp)
target_include_directories(power_state_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/host_stubs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/include"
)
target_sources(power_state_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/src/AudioService.cpp"
)
target_link_libraries(power_state_test PRIVATE digiradio_core)
add_test(NAME power_state_test COMMAND power_state_test)

add_executable(af_follower_test af_follower_test.cpp)
target_link_libraries(af_follower_test PRIVATE digiradio_core)
add_test(NAME af_follower_test COMMAND af_follower_test)

add_executable(dab_follower_test dab_follower_test.cpp)
target_link_libraries(dab_follower_test PRIVATE digiradio_core)
add_test(NAME dab_follower_test COMMAND dab_follower_test)

add_executable(signal_quality_test signal_quality_test.cpp)
target_link_libraries(signal_quality_test PRIVATE digiradio_core)
add_test(NAME signal_quality_test COMMAND signal_quality_test)

add_executable(pcm_resampler_test pcm_resampler_test.cpp)
target_link_libraries(pcm_resampler_test PRIVATE digiradio_core)
add_test(NAME pcm_resampler_test COMMAND pcm_resampler_test)

add_executable(icy_stream_filter_test icy_stream_filter_test.cpp)
target_link_libraries(icy_stream_filter_test PRIVATE digiradio_core)
add_test(NAME icy_stream_filter_test COMMAND icy_stream_filter_test)

add_executable(alarm_schedule_test alarm_schedule_test.cpp)
target_link_libraries(alarm_schedule_test PRIVATE digiradio_core)
add_test(NAME alarm_schedule_test COMMAND alarm_schedule_test)

add_executable(dsp_features_test dsp_features_test.cpp)
target_link_libraries(dsp_features_test PRIVATE digiradio_core)
add_test(NAME dsp_features_test COMMAND dsp_features_test)

add_executable(system_diagnostics_test system_diagnostics_test.cpp)
target_link_libraries(system_diagnostics_test PRIVATE digiradio_core)
add_test(NAME system_diagnostics_test COMMAND system_diagnostics_test)

add_executable(blob_store_test blob_store_test.cpp)
target_link_libraries(blob_store_test PRIVATE digiradio_core)
add_test(NAME blob_store_test COMMAND blob_store_test)

add_executable(dls_decoder_test dls_decoder_test.cpp)
target_link_libraries(dls_decoder_test PRIVATE digiradio_core)
add_test(NAME dls_decoder_test COMMAND dls_decoder_test)

add_executable(radio_spectrum_test radio_spectrum_test.cpp)
target_link_libraries(radio_spectrum_test PRIVATE digiradio_core)
add_test(NAME radio_spectrum_test COMMAND radio_spectrum_test)

add_executable(dab_return_policy_test dab_return_policy_test.cpp)
target_link_libraries(dab_return_policy_test PRIVATE digiradio_core)
add_test(NAME dab_return_policy_test COMMAND dab_return_policy_test)

add_executable(mot_slideshow_test mot_slideshow_test.cpp)
target_link_libraries(mot_slideshow_test PRIVATE digiradio_core)
add_test(NAME mot_slideshow_test COMMAND mot_slideshow_test)

add_executable(rds_rt_plus_test rds_rt_plus_test.cpp)
target_link_libraries(rds_rt_plus_test PRIVATE digiradio_core)
add_test(NAME rds_rt_plus_test COMMAND rds_rt_plus_test)

add_executable(json_text_test json_text_test.cpp)
target_link_libraries(json_text_test PRIVATE digiradio_core)
add_test(NAME json_text_test COMMAND json_text_test)

add_executable(web_radio_budget_test web_radio_budget_test.cpp)
target_link_libraries(web_radio_budget_test PRIVATE digiradio_core)
add_test(NAME web_radio_budget_test COMMAND web_radio_budget_test)

add_executable(audio_preset_test audio_preset_test.cpp)
target_link_libraries(audio_preset_test PRIVATE digiradio_core)
add_test(NAME audio_preset_test COMMAND audio_preset_test)

add_executable(preset_service_test preset_service_test.cpp)
target_include_directories(preset_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/host_stubs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/include"
)
target_sources(preset_service_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/src/AudioService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../services/audio/src/PresetService.cpp"
)
target_link_libraries(preset_service_test PRIVATE digiradio_core)
add_test(NAME preset_service_test COMMAND preset_service_test)
