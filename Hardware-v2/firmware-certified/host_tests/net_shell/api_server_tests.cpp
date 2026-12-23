// uses-cert: stamp-file GOLD 445E-4672-6A7F-AFC5
/// @file
/// ApiServer over the fake HTTP seam.
#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include "api/analog_endpoints.hpp"
#include "api_test_constants.hpp"
#include "api/api_constants.hpp"
#include "api/audio_codec.hpp"
#include "api/audio_endpoint.hpp"
#include "api/diag_endpoint.hpp"
#include "api/legacy_recovery_answer.hpp"
#include "api/route_table.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_reset_endpoint.hpp"
#include "api/station_tune_endpoint.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "api/wifi_endpoints.hpp"
#include "audio_test_profile.hpp"
#include "boot_shell/shell_constants.hpp"
#include "concurrent_reader.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_audio_control.hpp"
#include "fake_boot_parts.hpp"
#include "fake_diag_source.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_last_station.hpp"
#include "fake_station_reset.hpp"
#include "fake_station_store.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_long_parts.hpp"
#include "fake_tuner_control.hpp"
#include "fake_wifi_ports.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell_test_constants.hpp"
#include "real_endpoints.hpp"
#include "shell_test_constants.hpp"
#include "station_test_values.hpp"

namespace {

using boot::HttpMethod;
using boot_shell_test::FakeEndpoint;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using net_shell_test::AnalogFakes;
using net_shell_test::kAlarmsFake;
using net_shell_test::kAlarmsRefusalFake;
using net_shell_test::kAnalogAutoOffFake;
using net_shell_test::LongSide;
using net_shell_test::RealEndpoints;
using net_shell_test::kAnalogAutoOnFake;
using net_shell_test::kAnalogOffFake;
using net_shell_test::kAnalogOnFake;
using net_shell_test::kBatteryNoFake;
using net_shell_test::kBatteryYesFake;
using net_shell_test::kBandScanLong;
using net_shell_test::kSeekLong;
using net_shell_test::kStationScanLong;
using net_shell_test::kWifiScanLong;
using net_shell_test::kClockFake;
using net_shell_test::kDiagFake;
using net_shell_test::kFakeCount;
using net_shell_test::kAfFake;
using net_shell_test::kXtalCalibrateLong;
using net_shell_test::kXtalMeasureLong;
using net_shell_test::kAntennaFake;
using net_shell_test::kFakeOfRow;
using net_shell_test::kSignalFake;
using net_shell_test::kSpectrumFake;
using net_shell_test::kListFake;
using net_shell_test::kRemoveFake;
using net_shell_test::kReorderFake;
using net_shell_test::kResetFake;
using net_shell_test::kSafeFake;
using net_shell_test::kPlayFake;
using net_shell_test::kPowerFake;
using net_shell_test::kProfileFake;
using net_shell_test::kSleepFake;
using net_shell_test::kTuneFake;
using net_shell_test::kWifiProvisionFake;
using net_shell_test::kWifiResetFake;
using net_shell_test::kBassFake;
using net_shell_test::kBeepFake;
using net_shell_test::kBtAttemptsFake;
using net_shell_test::kBtCodecFake;
using net_shell_test::kBtConnectLong;
using net_shell_test::kBtOffLong;
using net_shell_test::kBtOnLong;
using net_shell_test::kBtReconnectLong;
using net_shell_test::kBtScanLong;
using net_shell_test::kBtDisconnectFake;
using net_shell_test::kBtPairFake;
using net_shell_test::kBtPairStopFake;
using net_shell_test::kBtPairedFake;
using net_shell_test::kBtSpeakerFake;
using net_shell_test::kBtStatusFake;
using net_shell_test::kResetSoundFake;
using net_shell_test::kStereoFake;
using net_shell_test::kLevelsFake;
using net_shell_test::kVuFake;
using net_shell_test::kParamsFake;
using net_shell_test::kFeaturesFake;
using net_shell_test::kBridgeOnFake;
using net_shell_test::kBridgeOffFake;
using net_shell_test::kEepromFake;
using net_shell_test::kEspI2sQueryFake;
using net_shell_test::kEspI2sOnFake;
using net_shell_test::kEspI2sOffFake;
using net_shell_test::kPresetListFake;
using net_shell_test::kPresetApplyFake;
using net_shell_test::kPresetSaveFake;
using net_shell_test::kPresetEraseFake;
using net_shell_test::kPresetDefaultsFake;

// uses-cert: stamp GOLD 0421-DC01-5F52-9DD4
class ApiServerTest : public ::testing::Test {
protected:
    FakeEspHttpApi http_;
    RealEndpoints endpoints_;
    LongSide long_;
    net_shell::ApiServer server_{
        http_, endpoints_.all(),
        long_.parts(endpoints_.extended.wifi.scan, endpoints_.radioLong(),
                    endpoints_.audio.bluetooth.longs.all())};

    /// Sends one request and returns the status answered, zero for none.
    // uses-cert: stamp GOLD 1181-10AC-55A2-DFE4
    std::uint16_t send(const api::ApiRoute& route, const std::string& body)
    {
        FakeHttpExchange exchange{body};
        static_cast<void>(
            http_.deliver(route.method, route.path, exchange));
        const auto& calls = exchange.stream.calls;
        // A chunked answer that ended whole is a 200.
        if (!calls.empty() && calls.back() == "end") {
            return boot::kHttpStatusOk;
        }
        return exchange.state.replyStatus;
    }
};

/// The server over one fake endpoint per endpoint reference.
// uses-cert: stamp GOLD 4A22-FFEA-F645-4110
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
                 fakes[kAntennaFake]}},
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
                fakes[net_shell_test::kCellFake]},
               {fakes[kListFake], fakes[kRemoveFake],
                fakes[kReorderFake], fakes[kResetFake], fakes[kTuneFake]},
               fakes[kDiagFake],
               {fakes[kAnalogOnFake], fakes[kAnalogOffFake],
                fakes[kAnalogAutoOnFake],
                fakes[kAnalogAutoOffFake]},
               {fakes[kWifiProvisionFake], fakes[kWifiResetFake],
                fakes[kSafeFake], fakes[kPowerFake],
                {fakes[kBatteryYesFake], fakes[kBatteryNoFake],
                 fakes[net_shell_test::kBatteryReadingFake]},
                fakes[net_shell_test::kVersionFake],
                net_shell_test::fakePages()},
               {fakes[kSleepFake], fakes[kAlarmsFake],
                fakes[kAlarmsRefusalFake], fakes[kClockFake]}},
        longSide.parts(longs[kWifiScanLong],
                       {longs[kSeekLong], longs[kStationScanLong],
                        longs[kBandScanLong],
                        longs[kXtalMeasureLong],
                        longs[kXtalCalibrateLong]},
                       {longs[kBtOnLong], longs[kBtOffLong],
                        longs[kBtScanLong], longs[kBtConnectLong],
                        longs[kBtReconnectLong]})};

    /// True when a request of the row reaches the endpoint it belongs to.
    // uses-cert: stamp GOLD 0308-59D7-7601-5861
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

}  // namespace

// uses-cert: stamp GOLD C615-4298-080C-39FB
TEST_F(ApiServerTest, RegistersEveryRowWithItsPathAndMethod)
{
    ASSERT_TRUE(server_.start().has_value());

    ASSERT_EQ(http_.state.routes.size(), api::kApiRouteCount);
    for (std::size_t row = 0; row < api::kApiRouteCount; ++row) {
        EXPECT_EQ(http_.state.routes[row].path,
                  api::kApiRouteTable[row].path);
        EXPECT_EQ(http_.state.routes[row].method,
                  api::kApiRouteTable[row].method);
    }
}

// uses-cert: stamp GOLD 3D9F-C455-36E3-4CA7
TEST_F(ApiServerTest, EveryRouteAsksTheGateAboutItsRowCommand)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        // The pages are public: it reads no state and asks no gate.
        if (std::string_view(route.path) == api::kPagePath ||
            std::string_view(route.path) == api::kUpdatePath ||
            std::string_view(route.path) == api::kSetupPath) {
            continue;
        }
        EXPECT_EQ(send(route, ""), boot::kHttpStatusForbidden) << route.path;
        EXPECT_EQ(endpoints_.ports.gate.asked, route.command) << route.path;
    }
}

// uses-cert: stamp GOLD 95D8-3E48-D2BB-5F25
TEST_F(ApiServerTest, EveryGetRouteReadsItsPortAndChangesNothing)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        if (route.method == HttpMethod::Get &&
            route.path != std::string_view(api::kDspCellPath)) {
            EXPECT_EQ(send(route, ""), boot::kHttpStatusOk) << route.path;
        }
    }
    EXPECT_EQ(endpoints_.ports.tuner.calls.reads, 2U);
    EXPECT_EQ(endpoints_.ports.audio.calls.reads, 1U);
    EXPECT_EQ(endpoints_.ports.stations.calls.reads, 1U);
    EXPECT_EQ(endpoints_.ports.diag.runs.count, 1U);
    EXPECT_EQ(endpoints_.extended.meters.follow.calls.reads, 1U);
    EXPECT_TRUE(endpoints_.extended.meters.follow.calls.changes.empty());
    EXPECT_EQ(endpoints_.extended.meters.meter.reads, 1U);
    EXPECT_EQ(endpoints_.extended.meters.sweeper.reads, 1U);
    EXPECT_TRUE(endpoints_.extended.meters.sweeper.started.empty());
    EXPECT_EQ(endpoints_.ports.stations.calls.mutations, 0U);
    EXPECT_EQ(endpoints_.ports.tuner.calls.mutations, 0U);
    EXPECT_EQ(endpoints_.ports.audio.calls.mutations, 0U);
}

// uses-cert: stamp GOLD C9B8-9A18-19C7-6090
TEST_F(ApiServerTest, TheDiagnosticsAreRegisteredForGet)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string()};
    const auto status =
        http_.deliver(HttpMethod::Get, api::kDiagPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusOk);
    EXPECT_EQ(endpoints_.ports.diag.runs.count, 1U);
}

// uses-cert: stamp GOLD 11A9-DEFF-83E1-C099
TEST_F(ApiServerTest, TheDiagnosticsAreNotRegisteredForPost)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string()};
    const auto status =
        http_.deliver(HttpMethod::Post, api::kDiagPath, exchange);

    EXPECT_FALSE(status.has_value());
    EXPECT_EQ(endpoints_.ports.diag.runs.count, 0U);
}

// uses-cert: stamp GOLD CA44-5832-75DA-559C
TEST_F(ApiServerTest, AProfileLongerThanTheBootLimitIsStillApplied)
{
    ASSERT_TRUE(server_.start().has_value());
    const std::string padding(boot_shell::kMaxRequestBodyBytes.value(), ' ');
    const std::string body =
        api::serializeAudioProfile(api_test::factoryProfile()) + padding;

    FakeHttpExchange exchange{body};
    const auto status = http_.deliver(HttpMethod::Put,
                                      api::kAudioProfilePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusOk);
    EXPECT_EQ(endpoints_.ports.audio.calls.mutations, 1U);
}

// uses-cert: stamp GOLD E479-B71B-202D-57BC
TEST_F(ApiServerTest, ABodyOverTheApiLimitIsRefused)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string(api::kMaxBodyBytes.value() + 1, ' ')};
    const auto status = http_.deliver(HttpMethod::Put,
                                      api::kAudioProfilePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusPayloadTooLarge);
}

// uses-cert: stamp GOLD FF43-C8BE-7E40-43FB
TEST_F(ApiServerTest, EveryRouteTakesABodyExactlyAtItsLimit)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        const std::string body(route.maxBody.value(), ' ');
        EXPECT_NE(send(route, body), boot::kHttpStatusPayloadTooLarge)
            << route.path;
    }
}

// uses-cert: stamp GOLD C364-B785-52C0-70A5
TEST_F(ApiServerTest, EveryRouteRefusesABodyOneByteOverItsLimit)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        FakeHttpExchange exchange{
            std::string(route.maxBody.value() + 1, ' ')};
        static_cast<void>(
            http_.deliver(route.method, route.path, exchange));
        EXPECT_EQ(exchange.state.replyStatus,
                  boot::kHttpStatusPayloadTooLarge) << route.path;
        EXPECT_EQ(exchange.state.replyBody, R"({"error":"body_too_large"})");
    }
}

// uses-cert: stamp GOLD 8F64-1768-F4A4-12F2
TEST_F(ApiServerTest, IsServingOnlyAfterAnAnsweredRequest)
{
    ASSERT_TRUE(server_.start().has_value());
    EXPECT_FALSE(server_.isServing());

    static_cast<void>(send(api::kApiRouteTable.front(), ""));

    EXPECT_TRUE(server_.isServing());
}

/// Serving is read from another task while the server task answers.
// uses-cert: stamp GOLD F615-BBDB-D191-F593
TEST_F(ApiServerTest, ServingIsReadWhileARequestIsServed)
{
    ASSERT_TRUE(server_.start().has_value());
    auto reader = boot_shell_test::readUntilTrue(
        [this] { return server_.isServing(); });

    static_cast<void>(send(api::kApiRouteTable.front(), ""));
    reader.request_stop();
    reader.join();

    EXPECT_TRUE(server_.isServing());
}

// uses-cert: stamp GOLD CE6D-78D6-9A6B-A17A
TEST_F(ApiServerTest, ARefusedRegistrationIsListenFailed)
{
    http_.state.faults.route = boot_shell_test::kEspErrInvalidArg;

    const auto result = server_.start();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), boot::BootError::ListenFailed);
    EXPECT_TRUE(http_.state.routes.empty());
}

// uses-cert: stamp GOLD 0A63-CF79-AC1E-9C0D
TEST(ApiServerMapping, EachRowReachesItsOwnEndpoint)
{
    MappingRig rig;
    ASSERT_TRUE(rig.server.start().has_value());

    for (std::size_t row = 0; row < api::kEndpointRouteCount; ++row) {
        EXPECT_TRUE(rig.reachesItsEndpoint(row))
            << api::kApiRouteTable[row].path;
    }
}

// uses-cert: stamp GOLD 1079-2760-B3B8-CDEA
TEST(ApiServerMapping, EachLongRowReachesItsOwnEndpoint)
{
    MappingRig rig;
    ASSERT_TRUE(rig.server.start().has_value());

    for (std::size_t row = 0; row < api::kLongRouteCount; ++row) {
        const api::ApiRoute& route = api::kLongRoutes[row];
        rig.longs[row].refused = api::okResponse(route.path);
        FakeHttpExchange exchange{std::string()};
        static_cast<void>(
            rig.http.deliver(route.method, route.path, exchange));
        EXPECT_EQ(exchange.state.replyBody, route.path);
    }
}

// uses-cert: stamp GOLD 65B4-3FB2-0C2B-82A0
TEST_F(ApiServerTest, TheResetIsRegisteredForPost)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string(R"({"confirm":"erase-stations"})")};
    const auto status = http_.deliver(HttpMethod::Post,
                                      api::kStationsResetPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusOk);
    EXPECT_EQ(endpoints_.ports.reset.resets, 1U);
}

// uses-cert: stamp GOLD 5C05-4515-C100-046D
TEST_F(ApiServerTest, TheStationTuneIsRegisteredForPost)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.stations.stations = {api_test::jazzStation()};

    FakeHttpExchange exchange{std::string(R"({"index":0})")};
    const auto status = http_.deliver(HttpMethod::Post,
                                      api::kStationsTunePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusOk);
    EXPECT_EQ(endpoints_.ports.tuner.calls.mutations, 1U);
}

// uses-cert: stamp GOLD 9B95-C86D-E37A-CB40
TEST_F(ApiServerTest, TheAnalogRoutesReachTheDispatcherPorts)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const api::ApiRoute& route : api::kAnalogRoutes) {
        EXPECT_EQ(send(route, ""), boot::kHttpStatusOk) << route.path;
    }

    const AnalogFakes& fakes = endpoints_.analog.fakes;
    EXPECT_EQ(fakes.control.calls.ons, 1U);
    EXPECT_EQ(fakes.control.calls.offs, 1U);
    EXPECT_EQ(fakes.store.writes, 2U);
}

// uses-cert: stamp GOLD 46E1-30EE-E8C5-C5E5
TEST_F(ApiServerTest, TheWifiScanRunsOnTheLongWorker)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string("{}")};
    static_cast<void>(http_.deliver(HttpMethod::Post, api::kWifiScanPath,
                                    exchange));

    EXPECT_EQ(long_.worker.works, 1U);
    EXPECT_EQ(endpoints_.extended.wifi.scanner.deadlines.size(), 1U);
    ASSERT_EQ(long_.deferring.held.size(), 1U);
    EXPECT_TRUE(long_.deferring.held.front().answer.has_value());
    EXPECT_TRUE(server_.isServing());
}

// uses-cert: stamp GOLD E0B8-B12B-AD86-0FD7
TEST_F(ApiServerTest, AFullLegacyAlarmTableIsRefusedAsNotAvailable)
{
    ASSERT_TRUE(server_.start().has_value());
    const std::string alarm =
        R"({"enabled":true,"action":"on","hour":23,"minute":59,"days":127,)"
        R"("source":"web","preset":0,"volume_db":-20,"duration_min":720,)"
        R"("fade_in_s":300,"url":")" +
        std::string(api_test::kLegacyUrlBytes, 'u') + R"("},)";
    std::string body = R"({"alarms":[)";
    for (std::size_t row = 0; row < api_test::kLegacyAlarmCount; ++row) {
        body += alarm;
    }
    body.back() = ']';

    FakeHttpExchange exchange{body + "}"};
    static_cast<void>(
        http_.deliver(HttpMethod::Put, api::kAlarmsPath, exchange));

    EXPECT_EQ(exchange.state.replyStatus,
              boot::kHttpStatusServiceUnavailable);
    EXPECT_EQ(exchange.state.replyBody, R"({"error":"not_available"})");
}

// uses-cert: stamp GOLD E80C-1F6E-7B56-DF17
TEST_F(ApiServerTest, NoImageConfirmationRouteExists)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const HttpMethod method : {HttpMethod::Get, HttpMethod::Post}) {
        FakeHttpExchange exchange{std::string()};
        EXPECT_FALSE(http_.deliver(method, "/api/system/confirm", exchange)
                         .has_value());
    }
}

// uses-cert: stamp GOLD BC90-5923-E38E-CFDC
TEST(ApiServerSlots, TheServerHasOneSlotForEveryRowOfTheTables)
{
    EXPECT_EQ(boot_shell::kApplicationRouteSlots, api::kApiRouteCount);
}
