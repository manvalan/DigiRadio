// uses-cert: stamp-file GOLD 558B-D9A2-2127-8128
/// @file
/// The server over one fake endpoint per endpoint reference.
#pragma once

#include <array>
#include <string>

#include "api/route_table.hpp"
#include "endpoint_test_support.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_long_parts.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell_test_constants.hpp"
#include "real_endpoints.hpp"

namespace net_shell_test {

using boot_shell_test::FakeEndpoint;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;

/// The server over one fake endpoint per endpoint reference.
// uses-cert: stamp GOLD 9C19-7CEC-2D7F-D515
struct MappingRig {
    FakeEspHttpApi http;
    std::array<FakeEndpoint, kFakeCount> fakes;
    net_shell_test::FakeSlideStore slides;
    api_test::FakeCommandGate slideGate;
    /// The long endpoints, in the order of the long rows.
    std::array<net_shell_test::FakeLongEndpoint, api::kLongRouteCount> longs;
    LongSide longSide;
    net_shell::ApiServer server{
        http, {{fakes[0], fakes[1], fakes[2], fakes[kPlayFake],
                {fakes[kAfFake], fakes[kSignalFake],
                 fakes[kSpectrumFake],
                 {slides, slideGate},
                 fakes[kAntennaFake],
                 {fakes[kCurveFake], fakes[kCurveCancelFake],
                  fakes[kCurveApplyFake], fakes[kCurveFactoryFake]},
                 {fakes[kCrystalJobFake], fakes[kCrystalJobCancelFake],
                  fakes[kCrystalJobFactoryFake]}}},
               {fakes[kProfileFake],
                {fakes[kStereoFake], fakes[kBassFake], fakes[kBeepFake],
                 fakes[kResetSoundFake]},
                {fakes[kLevelsFake], fakes[kVuFake], fakes[kParamsFake],
                                fakes[kFeaturesFake], fakes[kBridgeOnFake],
                 fakes[kBridgeOffFake], fakes[kEepromFake]},
                {fakes[kPresetListFake], fakes[kPresetApplyFake],
                 fakes[kPresetSaveFake], fakes[kPresetEraseFake],
                 fakes[kPresetDefaultsFake]},
                {fakes[kEspI2sQueryFake], fakes[kEspI2sOnFake],
                 fakes[kEspI2sOffFake]},
                {fakes[kBtStatusFake], fakes[kBtPairedFake],
                 fakes[kBtCodecFake], fakes[kBtSpeakerFake],
                 {fakes[kBtPairFake], fakes[kBtPairStopFake],
                  fakes[kBtDisconnectFake], fakes[kBtAttemptsFake]}},
                {fakes[net_shell_test::kMixerFake],
                 fakes[net_shell_test::kScenesFake],
                 fakes[net_shell_test::kEqualizerFake],
                 fakes[net_shell_test::kSpeakerOutputFake],
                 fakes[net_shell_test::kToslinkOutputFake],
                 fakes[net_shell_test::kEsp32OutputFake]}},
               {fakes[kListFake], fakes[kRemoveFake],
                fakes[kReorderFake], fakes[kResetFake], fakes[kTuneFake]},
               fakes[kDiagFake],
               {fakes[kAnalogOnFake], fakes[kAnalogOffFake],
                fakes[kAnalogAutoOnFake], fakes[kAnalogAutoOffFake],
                fakes[net_shell_test::kListenStopFake]},
               {{fakes[kWifiProvisionFake], fakes[kWifiResetFake]},
                fakes[kSafeFake], fakes[kPowerFake],
                {fakes[kBatteryYesFake], fakes[kBatteryNoFake],
                 fakes[net_shell_test::kBatteryReadingFake],
                  fakes[net_shell_test::kElectricalFake]},
                fakes[net_shell_test::kVersionFake],
                fakes[net_shell_test::kFsFormatFake],
                net_shell_test::fakePages()},
               {fakes[kSleepFake], fakes[kAlarmsFake],
                fakes[kAlarmsRefusalFake], fakes[kClockFake]}},
        longSide.parts(longs[kWifiScanLong],
                       {longs[kSeekLong], longs[kStationScanLong],
                        longs[kBandScanLong],
                        longs[kXtalMeasureLong], longs[kXtalCalibrateLong]},
                       {longs[kBtOnLong], longs[kBtOffLong],
                        longs[kBtScanLong], longs[kBtConnectLong],
                        longs[kBtReconnectLong]})};

    /// True when a request of the row reaches the endpoint it belongs to.
    // uses-cert: stamp GOLD 85ED-CECA-49A4-6862
    bool reachesItsEndpoint(std::size_t row) const
    {
        const api::ApiRoute& route = api::kApiRouteTable[row];
        const FakeEndpoint& expected = fakes[kFakeOfRow[row]];
        const int before = expected.log->count;
        FakeHttpExchange exchange{std::string()};
        return http.deliver(route.method, route.path, exchange) &&
               expected.log->count == before + 1;
    }
};

}  // namespace net_shell_test
