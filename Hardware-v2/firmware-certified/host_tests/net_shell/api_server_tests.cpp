// uses-cert: stamp-file GOLD 8472-58D2-29BB-337C
/// @file
/// ApiServer over the fake HTTP seam.
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>

#include "api/analog_endpoints.hpp"
#include "api/api_constants.hpp"
#include "api/audio_codec.hpp"
#include "api/audio_endpoint.hpp"
#include "api/diag_endpoint.hpp"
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
#include "shell_test_constants.hpp"
#include "station_test_values.hpp"

namespace {

using boot::HttpMethod;
using boot_shell_test::FakeEndpoint;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using net_shell_test::kAnalogAutoOffFake;
using net_shell_test::kAnalogAutoOnFake;
using net_shell_test::kAnalogOffFake;
using net_shell_test::kAnalogOnFake;
using net_shell_test::kDiagFake;
using net_shell_test::kFakeCount;
using net_shell_test::kFakeOfRow;
using net_shell_test::kListFake;
using net_shell_test::kRemoveFake;
using net_shell_test::kReorderFake;
using net_shell_test::kResetFake;
using net_shell_test::kPlayFake;
using net_shell_test::kProfileFake;
using net_shell_test::kSeekFake;
using net_shell_test::kTuneFake;
using net_shell_test::kWifiProvisionFake;
using net_shell_test::kWifiResetFake;

/// The two ports only the station recall uses.
// uses-cert: stamp GOLD FBA3-2019-863C-CC7C
struct RecallPorts {
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
};

/// The fake ports and gate under the real endpoints.
// uses-cert: stamp GOLD 13BE-E583-A499-8747
struct Ports {
    api_test::FakeTunerControl tuner;
    api_test::FakeAudioControl audio;
    api_test::FakeStationStore stations;
    api_test::FakeStationReset reset;
    api_test::FakeDiagSource diag;
    api_test::FakeCommandGate gate;
    RecallPorts recall;
};

/// The real tuner endpoints of net_api.
// uses-cert: stamp GOLD E13E-B545-59C5-0177
struct TunerSide {
    // uses-cert: stamp GOLD CE28-8FD6-97C1-1C2A
    explicit TunerSide(Ports& ports)
        : status(ports.tuner, ports.gate),
          services(ports.tuner, ports.gate),
          tune(ports.tuner, ports.gate),
          play(ports.tuner, ports.gate),
          seek(ports.tuner, ports.gate)
    {
    }

    api::TunerStatusEndpoint status;
    api::TunerServicesEndpoint services;
    api::TunerTuneEndpoint tune;
    api::TunerPlayEndpoint play;
    api::TunerSeekEndpoint seek;
};

/// The real station endpoints of net_api.
// uses-cert: stamp GOLD FE73-6E2E-4CD0-D506
struct StationSide {
    // uses-cert: stamp GOLD BA57-0846-9428-1C6E
    explicit StationSide(Ports& ports)
        : list(ports.stations, ports.gate),
          remove(ports.stations, ports.gate),
          reorder(ports.stations, ports.gate),
          reset(ports.reset, ports.gate),
          recaller(ports.tuner, ports.recall.profile, ports.recall.last),
          tune(ports.stations, recaller, ports.gate)
    {
    }

    api::StationsEndpoint list;
    api::StationRemoveEndpoint remove;
    api::StationReorderEndpoint reorder;
    api::StationsResetEndpoint reset;
    api::StationRecaller recaller;
    api::StationTuneEndpoint tune;
};

/// The fakes behind the analog endpoints.
// uses-cert: stamp GOLD 75BE-E243-9274-DA99
struct AnalogFakes {
    commands::CommandDispatcher dispatcher;
    api_test::FakeAnalogSwitch control;
    api_test::FakeAutoStore store;
    api_test::FakeClock clock;
};

/// The real analog endpoints of net_api.
// uses-cert: stamp GOLD E917-2865-59E9-6C7F
struct AnalogSide {
    // uses-cert: stamp GOLD 5A83-313C-046B-B6C7
    explicit AnalogSide(Ports& ports)
        : power{fakes.dispatcher, fakes.control, fakes.clock, ports.gate},
          autos{fakes.dispatcher, fakes.store, ports.gate}
    {
    }

    AnalogFakes fakes;
    api::AnalogPowerPorts power;
    api::AnalogAutoPorts autos;
    api::AnalogPowerEndpoint on{power, api::AnalogSwitch::On};
    api::AnalogPowerEndpoint off{power, api::AnalogSwitch::Off};
    api::AnalogAutoEndpoint autoOn{autos, api::AnalogSwitch::On};
    api::AnalogAutoEndpoint autoOff{autos, api::AnalogSwitch::Off};
};

/// The real Wi-Fi endpoints of net_api and their fake ports.
// uses-cert: stamp GOLD 63B2-9521-03FB-E8E6
struct WifiSide {
    // uses-cert: stamp GOLD A541-86EF-0C68-8F18
    explicit WifiSide(Ports& ports)
        : provision(setup, restart, ports.gate),
          reset(setup, restart, ports.gate),
          scan(scanner, ports.gate)
    {
    }

    api_test::FakeWifiSetup setup;
    api_test::FakeWifiScan scanner;
    api_test::FakeRestartScheduler restart;
    api::WifiProvisionEndpoint provision;
    api::WifiResetEndpoint reset;
    api::WifiScanEndpoint scan;
};

/// The worker and the holding seam behind the long routes.
// uses-cert: stamp GOLD 14D3-AAAE-98F8-31C4
struct LongSide {
    net_shell_test::InlineWorker worker;
    net_shell_test::FakeDeferringApi deferring;

    // uses-cert: stamp GOLD 0C4F-C0BC-4355-9A2C
    net_shell::LongApiParts parts(api::ILongEndpoint& wifiScan)
    {
        return {worker, deferring, wifiScan};
    }
};

/// Every real endpoint over its fake port.
// uses-cert: stamp GOLD B2A6-FE79-011A-9906
struct RealEndpoints {
    Ports ports;
    TunerSide tuner{ports};
    api::AudioProfileEndpoint profile{ports.audio, ports.gate};
    StationSide stations{ports};
    api::DiagEndpoint diag{ports.diag, ports.gate};
    AnalogSide analog{ports};
    WifiSide wifi{ports};

    /// The references the server takes.
    // uses-cert: stamp GOLD F9B2-273E-72A0-96F3
    net_shell::ApiEndpoints all()
    {
        return {{tuner.status, tuner.services, tuner.tune, tuner.play,
                 tuner.seek},
                profile,
                {stations.list, stations.remove, stations.reorder,
                 stations.reset, stations.tune},
                diag,
                {analog.on, analog.off, analog.autoOn,
                 analog.autoOff},
                {wifi.provision, wifi.reset}};
    }
};

// uses-cert: stamp GOLD D1D2-95B5-289E-236C
class ApiServerTest : public ::testing::Test {
protected:
    FakeEspHttpApi http_;
    RealEndpoints endpoints_;
    LongSide long_;
    net_shell::ApiServer server_{http_, endpoints_.all(),
                                 long_.parts(endpoints_.wifi.scan)};

    /// Sends one request and returns the status answered, zero for none.
    // uses-cert: stamp GOLD 418F-E98F-F489-A9F2
    std::uint16_t send(const api::ApiRoute& route, const std::string& body)
    {
        FakeHttpExchange exchange{body};
        static_cast<void>(
            http_.deliver(route.method, route.path, exchange));
        return exchange.state.replyStatus;
    }
};

/// The server over one fake endpoint per endpoint reference.
// uses-cert: stamp GOLD B3AD-C438-9F49-D7A7
struct MappingRig {
    FakeEspHttpApi http;
    std::array<FakeEndpoint, kFakeCount> fakes;
    net_shell_test::FakeLongEndpoint wifiScan;
    LongSide longSide;
    net_shell::ApiServer server{
        http, {{fakes[0], fakes[1], fakes[2], fakes[kPlayFake],
                fakes[kSeekFake]},
               fakes[kProfileFake],
               {fakes[kListFake], fakes[kRemoveFake],
                fakes[kReorderFake], fakes[kResetFake], fakes[kTuneFake]},
               fakes[kDiagFake],
               {fakes[kAnalogOnFake], fakes[kAnalogOffFake],
                fakes[kAnalogAutoOnFake],
                fakes[kAnalogAutoOffFake]},
               {fakes[kWifiProvisionFake], fakes[kWifiResetFake]}},
        longSide.parts(wifiScan)};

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

// uses-cert: stamp GOLD FCFC-0C4D-6CBC-FCCF
TEST_F(ApiServerTest, EveryRouteAsksTheGateAboutItsRowCommand)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        EXPECT_EQ(send(route, ""), boot::kHttpStatusForbidden) << route.path;
        EXPECT_EQ(endpoints_.ports.gate.asked, route.command) << route.path;
    }
}

// uses-cert: stamp GOLD D605-32ED-BE28-81D8
TEST_F(ApiServerTest, EveryGetRouteReadsItsPortAndChangesNothing)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const api::ApiRoute& route : api::kApiRouteTable) {
        if (route.method == HttpMethod::Get) {
            EXPECT_EQ(send(route, ""), boot::kHttpStatusOk) << route.path;
        }
    }
    EXPECT_EQ(endpoints_.ports.tuner.calls.reads, 2U);
    EXPECT_EQ(endpoints_.ports.audio.calls.reads, 1U);
    EXPECT_EQ(endpoints_.ports.stations.calls.reads, 1U);
    EXPECT_EQ(endpoints_.ports.diag.runs.count, 1U);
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

// uses-cert: stamp GOLD 5363-86D0-F125-7DD2
TEST_F(ApiServerTest, TheWifiScanRunsOnTheLongWorker)
{
    ASSERT_TRUE(server_.start().has_value());

    FakeHttpExchange exchange{std::string("{}")};
    static_cast<void>(http_.deliver(HttpMethod::Post, api::kWifiScanPath,
                                    exchange));

    EXPECT_EQ(long_.worker.works, 1U);
    EXPECT_EQ(endpoints_.wifi.scanner.deadlines.size(), 1U);
    ASSERT_EQ(long_.deferring.held.size(), 1U);
    EXPECT_TRUE(long_.deferring.held.front().answer.has_value());
    EXPECT_TRUE(server_.isServing());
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
