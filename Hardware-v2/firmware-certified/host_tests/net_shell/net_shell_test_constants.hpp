// uses-cert: stamp-file GOLD A64E-E547-2491-01ED
/// @file
/// Numbers of the net_shell tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "api/route_paths.hpp"
#include "api/route_table.hpp"
#include "boot_shell/esp_values.hpp"
#include "net_shell/mdns_constants.hpp"

namespace net_shell_test {

/// Rows a server takes before it refuses one, in the resume test.
constexpr std::size_t kRoutesBeforeRefusal = 5;

/// The page the ApiServer tests serve instead of the embedded one.
constexpr std::string_view kFakePage{"fake gzip page"};

/// The update page the ApiServer tests serve.
constexpr std::string_view kFakeUpdatePage{"fake gzip update page"};

/// The setup page the ApiServer tests serve.
constexpr std::string_view kFakeSetupPage{"fake gzip setup page"};

/// Position of the play endpoint among the fakes.
constexpr std::size_t kPlayFake = 3;

/// Position of the audio profile endpoint among the fakes.
constexpr std::size_t kProfileFake = 4;

/// Positions of the station endpoints among the fakes.
constexpr std::size_t kListFake = 5;
constexpr std::size_t kRemoveFake = 6;
constexpr std::size_t kReorderFake = 7;
constexpr std::size_t kResetFake = 8;
constexpr std::size_t kTuneFake = 9;

/// Position of the diagnostics endpoint among the fakes.
constexpr std::size_t kDiagFake = 10;

/// Position of the analog power-on endpoint among the fakes; off, auto on
/// and auto off follow it.
constexpr std::size_t kAnalogOnFake = 11;
constexpr std::size_t kAnalogOffFake = 12;
constexpr std::size_t kAnalogAutoOnFake = 13;
constexpr std::size_t kAnalogAutoOffFake = 14;

/// Positions of the Wi-Fi endpoints among the fakes.
constexpr std::size_t kWifiProvisionFake = 15;
constexpr std::size_t kWifiResetFake = 16;

/// Position of the safe image alias among the fakes.
constexpr std::size_t kSafeFake = 17;

/// Position of the standby endpoint among the fakes.
constexpr std::size_t kPowerFake = 18;

/// Positions of the battery endpoints among the fakes.
constexpr std::size_t kBatteryYesFake = 19;
constexpr std::size_t kBatteryNoFake = 20;

/// Position of the sleep timer endpoint among the fakes.
constexpr std::size_t kSleepFake = 21;

/// Positions of the two alarm endpoints among the fakes.
constexpr std::size_t kAlarmsFake = 22;
constexpr std::size_t kAlarmsRefusalFake = 23;
constexpr std::size_t kClockFake = 24;

/// Positions of the extended radio endpoints among the fakes.
constexpr std::size_t kAfFake = 25;
constexpr std::size_t kSignalFake = 26;
constexpr std::size_t kSpectrumFake = 27;
constexpr std::size_t kAntennaFake = 28;

/// Positions of the endpoints of the antenna curve.
constexpr std::size_t kCurveFake = 66;
constexpr std::size_t kCurveCancelFake = 67;
constexpr std::size_t kCurveApplyFake = 68;
constexpr std::size_t kCurveFactoryFake = 69;

/// Positions of the endpoints of the crystal job.
constexpr std::size_t kCrystalJobFake = 70;
constexpr std::size_t kCrystalJobCancelFake = 71;
constexpr std::size_t kCrystalJobFactoryFake = 72;

/// Positions of the enhancement endpoints among the fakes.
constexpr std::size_t kStereoFake = 29;
constexpr std::size_t kBassFake = 30;
constexpr std::size_t kBeepFake = 31;
constexpr std::size_t kResetSoundFake = 32;

/// Positions of the meter endpoints among the fakes.
constexpr std::size_t kLevelsFake = 33;
constexpr std::size_t kVuFake = 34;

/// Position of the parameter endpoint among the fakes.
constexpr std::size_t kParamsFake = 35;

/// Position of the features endpoint among the fakes.
constexpr std::size_t kFeaturesFake = 36;

/// Positions of the preset endpoints among the fakes.
constexpr std::size_t kPresetListFake = 37;
constexpr std::size_t kPresetApplyFake = 38;
constexpr std::size_t kPresetSaveFake = 39;
constexpr std::size_t kPresetEraseFake = 40;
constexpr std::size_t kPresetDefaultsFake = 41;

/// Positions of the bridge endpoints among the fakes.
constexpr std::size_t kBridgeOnFake = 42;
constexpr std::size_t kBridgeOffFake = 43;

/// Positions of the board option endpoints among the fakes.
constexpr std::size_t kEspI2sQueryFake = 44;
constexpr std::size_t kEspI2sOnFake = 45;
constexpr std::size_t kEspI2sOffFake = 46;

/// Positions of the Bluetooth query endpoints among the fakes.
constexpr std::size_t kBtStatusFake = 47;
constexpr std::size_t kBtPairedFake = 48;
constexpr std::size_t kBtCodecFake = 49;
constexpr std::size_t kBtSpeakerFake = 50;

/// Positions of the Bluetooth command endpoints among the fakes.
constexpr std::size_t kBtPairFake = 51;
constexpr std::size_t kBtPairStopFake = 52;
constexpr std::size_t kBtDisconnectFake = 53;
constexpr std::size_t kBtAttemptsFake = 54;

/// Position of the DSP EEPROM endpoint among the fakes.
constexpr std::size_t kEepromFake = 55;

/// Position of the version endpoint among the fakes.
constexpr std::size_t kVersionFake = 56;

/// Position of the battery reading endpoint among the fakes.
constexpr std::size_t kBatteryReadingFake = 57;

/// Position of the electrical reading endpoint among the fakes.
constexpr std::size_t kElectricalFake = 59;

/// Position of the format endpoint of the filesystem among the fakes.
constexpr std::size_t kFsFormatFake = 65;

/// Position of the stop of a person among the fakes.
constexpr std::size_t kListenStopFake = 58;

/// Position of the mixer endpoint among the fakes.
constexpr std::size_t kMixerFake = 59;
/// Positions of the scenes, the equalizer and the outputs among the fakes.
constexpr std::size_t kScenesFake = 60;
constexpr std::size_t kEqualizerFake = 61;
constexpr std::size_t kSpeakerOutputFake = 62;
constexpr std::size_t kToslinkOutputFake = 63;
constexpr std::size_t kEsp32OutputFake = 64;

/// One request the app sends.
// uses-cert: stamp GOLD 98F9-DAAB-0B2B-0361
struct Sent {
    /// Its method.
    boot::HttpMethod method;
    /// Its path.
    const char* path;
    /// Its body.
    const char* body;
};

/// The Bluetooth changes, as the app sends them.
constexpr auto kBtChanges = std::to_array<Sent>({
    {boot::HttpMethod::Post, "/api/bluetooth/pair", "{}"},
    {boot::HttpMethod::Post, "/api/bluetooth/pair/stop", "{}"},
    {boot::HttpMethod::Post, "/api/bluetooth/disconnect", "{}"},
    {boot::HttpMethod::Post, "/api/bluetooth/speaker",
     R"({"mac":"000C8A78AB62","name":"Bose"})"},
    {boot::HttpMethod::Delete, "/api/bluetooth/speaker", ""},
    {boot::HttpMethod::Post, "/api/bluetooth/auto-reconnect",
     R"({"times":3})"},
    {boot::HttpMethod::Post, "/api/bluetooth/a2dp-codec",
     R"({"codec_mask":63})"},
});

/// How many of them reach the module.
constexpr std::size_t kBtControlChanges = 5;

/// The Bluetooth long operations, as the app asks them.
constexpr auto kBtLongOperations = std::to_array<Sent>({
    {boot::HttpMethod::Post, "/api/bluetooth/enable", "{}"},
    {boot::HttpMethod::Post, "/api/bluetooth/disable", "{}"},
    {boot::HttpMethod::Post, "/api/bluetooth/scan", R"({"seconds":45})"},
    {boot::HttpMethod::Post, "/api/bluetooth/connect",
     R"({"mac":"000C8A78AB62","name":"Bose","save":true})"},
    {boot::HttpMethod::Post, "/api/bluetooth/reconnect", "{}"},
});

/// Queries of the Bluetooth state that the GET rows make.
constexpr std::size_t kBtStateQueries = 3;

/// Rows that share their endpoint with the row before them.
constexpr std::size_t kSharedRows = 24;

/// Endpoint references of the server: one per row but the shared ones.
constexpr std::size_t kFakeCount = api::kEndpointRouteCount - kSharedRows;

/// The fake that each row answered on the server task must reach; the audio
/// profile, the station list, the standby, the sleep timer, the clock, the
/// following, the sweep, the parameters, the features and the DSP EEPROM serve
/// two rows each. The stop of a person comes after the analog rows.
constexpr std::array<std::size_t, api::kEndpointRouteCount> kFakeOfRow{
    0, 1, 2,  3,  4,  4,  5,  5,  6,
    7, 8, 9, 10, 11, 12, 13, 14, 58, 15, 16, 17,
    18, 18, 19, 20, 56, 57, 59, 65, 21, 21, 22, 23, 24, 24,
    25, 25, 26, 27, 27, 28, 66, 66, 67, 68, 69, 70, 70, 71, 72,
    29, 30, 31, 32,
    33, 34, 35, 35, 36, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
    59, 59, 55, 55, 47, 48, 49, 50,
    51, 52, 53, 50, 50, 54, 49,
    60, 60, 60, 60, 61, 61, 61, 61, 62, 62, 63, 63, 64, 64};

/// Positions of the long endpoints, in the order of the long rows.
constexpr std::size_t kWifiScanLong = 0;
constexpr std::size_t kSeekLong = 1;
constexpr std::size_t kStationScanLong = 2;
constexpr std::size_t kBandScanLong = 3;
constexpr std::size_t kXtalMeasureLong = 4;
constexpr std::size_t kXtalCalibrateLong = 5;

/// Positions of the Bluetooth long endpoints.
constexpr std::size_t kBtOnLong = 6;
constexpr std::size_t kBtOffLong = 7;
constexpr std::size_t kBtScanLong = 8;
constexpr std::size_t kBtConnectLong = 9;
constexpr std::size_t kBtReconnectLong = 10;

/// Address whose suffix the app writes as "cc4db4".
constexpr net_shell::MacAddress kBoardMac{0x00, 0x04, 0xA3,
                                          0xCC, 0x4D, 0xB4};

/// Address whose suffix bytes need a leading zero.
constexpr net_shell::MacAddress kPaddedMac{0x00, 0x04, 0xA3,
                                           0x0A, 0x00, 0x01};

/// Failure code of a scripted responder call.
constexpr boot_shell::EspCode kMdnsFault = 0x103;

/// ESP_ERR_INVALID_ARG, what mdns 1.16.1 answers to "Service already
/// exists".
constexpr boot_shell::EspCode kMdnsServiceExists = 0x102;

/// ESP_ERR_INVALID_STATE: what the strict fake answers to a second init,
/// so that an announcer starting the responder twice is caught.
constexpr boot_shell::EspCode kMdnsAlreadyStarted = 0x103;

/// The row of the long route tests.
constexpr api::ApiRoute kLongRow{"/api/test/long", boot::HttpMethod::Post,
                                 commands::CommandId::RadioControl};

/// Requests of the test that loads the long worker.
constexpr int kStormRequests = 200;

/// Most bytes of a row of the route table and of the object that serves one
/// endpoint route, on the 64-bit host; on the target they are smaller.
constexpr std::size_t kRouteRowMaxBytes = 24;
constexpr std::size_t kRouteObjectMaxBytes = 200;

}  // namespace net_shell_test
