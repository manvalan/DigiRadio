// uses-cert: stamp-file GOLD F67F-F760-1470-BD9E
/// @file
/// POST /api/bluetooth/enable, disable, scan, connect and reconnect.

#include <gtest/gtest.h>

#include <string>

#include "api/bluetooth_long_endpoints.hpp"
#include "api/long_constants.hpp"
#include "bluetooth_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_bluetooth_control.hpp"
#include "fake_bluetooth_discovery.hpp"
#include "fake_bluetooth_ports.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// The fakes under the endpoints.
// uses-cert: stamp GOLD 1A99-3CD3-ED06-6523
struct Fakes {
    api_test::FakeBluetoothControl control;
    api_test::FakeBluetoothDiscovery discovery;
    api_test::FakeCommandGate gate;
};

/// The fakes and the five long endpoints over them.
// uses-cert: stamp GOLD FEA0-BCEF-5A8C-BA3F
struct Rig {
    Fakes fakes;
    api::BluetoothPowerEndpoint on{fakes.control, fakes.gate,
                                   api::BtPower::On};
    api::BluetoothPowerEndpoint off{fakes.control, fakes.gate,
                                    api::BtPower::Off};
    api::BluetoothScanEndpoint scan{fakes.discovery, fakes.gate};
    api::BluetoothConnectEndpoint connect{fakes.discovery, fakes.gate};
    api::BluetoothReconnectEndpoint reconnect{fakes.discovery, fakes.gate};
};

// uses-cert: stamp GOLD 2FC0-2247-1A21-A52E
boot::HttpResponse post(api::ILongEndpoint& endpoint,
                        const std::string& body = std::string())
{
    api_test::LongAsEndpoint plain(endpoint);
    return plain.handle(requestOf(HttpMethod::Post, body));
}

// uses-cert: stamp GOLD 60F5-6AF3-CBB6-5924
std::string errorBody(const char* reason)
{
    return std::string(R"({"status":"error","reason":")") + reason + R"("})";
}

/// A scan body and the seconds it asks.
// uses-cert: stamp GOLD AE69-8F4B-82F1-0BB6
struct Asked {
    const char* body;
    int seconds;
};

constexpr auto kScanBodies = std::to_array<Asked>({
    {"", api_test::kStandardScanSeconds},
    {"{}", api_test::kStandardScanSeconds},
    {R"({"seconds":1})", 1},
    {R"({"seconds":255})", api_test::kLongestScanSeconds},
    {R"({"seconds":0})", api_test::kStandardScanSeconds},
    {R"({"seconds":256})", api_test::kStandardScanSeconds},
    {R"({"seconds":-1})", api_test::kStandardScanSeconds},
});

/// A refused body and its reason.
// uses-cert: stamp GOLD BE4F-B312-787B-2636
struct BadBody {
    const char* body;
    const char* reason;
};

constexpr auto kBadConnects = std::to_array<BadBody>({
    {"", "invalid_mac"},
    {"mac", "invalid_mac"},
    {"{}", "invalid_mac"},
    {R"({"mac":7})", "invalid_mac"},
    {R"({"mac":"000C8A78AB6"})", "invalid_mac"},
    {R"({"mac":"000C8A78AB62","name":7})", "invalid_json"},
    {R"({"mac":"000C8A78AB62","save":"yes"})", "invalid_json"},
});

}  // namespace

// uses-cert: stamp GOLD 3DA6-925D-8661-1F1A
TEST(BluetoothPower, OnAndOffAnswerAsTheLegacy)
{
    Rig rig;

    EXPECT_EQ(post(rig.on).body, R"({"status":"enabled"})");
    EXPECT_EQ(post(rig.off).body, R"({"status":"disabled"})");

    EXPECT_EQ(rig.fakes.control.calls.powers,
              (std::vector{api::BtPower::On, api::BtPower::Off}));
    EXPECT_EQ(rig.fakes.control.calls.deadlines.front(),
              api::kBtPowerDeadline);
}

// uses-cert: stamp GOLD A5B8-C9DB-F9BE-90B2
TEST(BluetoothPower, WithTheAnalogSectionOffItIs503)
{
    Rig rig;
    rig.fakes.control.failure = api::PortFailure::AnalogOff;

    const auto response = post(rig.on);

    EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, errorBody("analog_off"));
}

// uses-cert: stamp GOLD 4F44-F5A6-BD0E-2C39
TEST(BluetoothScan, TheBodyChoosesTheSecondsAndTheDeadlineAddsTheMargin)
{
    Rig rig;
    for (const Asked& asked : kScanBodies) {
        static_cast<void>(post(rig.scan, asked.body));
        const auto seconds =
            rig.fakes.discovery.calls.scans.back().value();

        EXPECT_EQ(seconds.value(), asked.seconds) << asked.body;
        EXPECT_EQ(rig.fakes.discovery.calls.deadlines.back(),
                  core::Delay<core::ms>(
                      (asked.seconds + api_test::kScanMarginSeconds) *
                      api_test::kMillisPerSecond));
    }
}

// uses-cert: stamp GOLD 128A-6FFA-96EA-EF72
TEST(BluetoothScan, AnUnreadableBodyOrAWrongTypeStartsNoScan)
{
    Rig rig;

    for (const char* body : {"seconds", R"({"seconds":"45"})"}) {
        const auto response = post(rig.scan, body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body, errorBody("invalid_json")) << body;
    }
    EXPECT_TRUE(rig.fakes.discovery.calls.scans.empty());
}

// uses-cert: stamp GOLD 970A-90D5-7483-8071
TEST(BluetoothScan, TheDevicesAreListedWithTheirSignal)
{
    Rig rig;
    rig.fakes.discovery.found = {
        {{api::BtDeviceIndex(api_test::kPairedIndex),
          core::MacAddress(api_test::kSpeakerMac),
          *api::BtPeerName::make("Bose")},
         core::Level<core::dBm>(api_test::kSpeakerRssi)}};

    EXPECT_EQ(post(rig.scan).body,
              R"({"devices":[{"index":1,"mac":"000C8A78AB62",)"
              R"("name":"Bose","rssi_dbm":-61}]})");
}

// uses-cert: stamp GOLD 7905-FDC6-E3CD-C365
TEST(BluetoothConnect, TheSpeakerIsAskedWithItsNameAndMemory)
{
    Rig rig;

    const auto response = post(
        rig.connect,
        R"({"mac":"000c8a78ab62","name":"Bose","save":true})");

    EXPECT_EQ(response.body, R"({"status":"connected"})");
    const auto& asked = rig.fakes.discovery.calls.connections.at(0);
    EXPECT_EQ(asked.mac, core::MacAddress(api_test::kSpeakerMac));
    EXPECT_EQ(asked.name.text(), "Bose");
    EXPECT_EQ(asked.memory, api::SpeakerMemory::Keep);
    EXPECT_EQ(rig.fakes.discovery.calls.deadlines.at(0),
              api::kBtConnectDeadline);
}

// uses-cert: stamp GOLD 09F7-6112-4B4E-2E1A
TEST(BluetoothConnect, WithoutSaveTheSpeakerIsNotKept)
{
    Rig rig;

    static_cast<void>(post(rig.connect, R"({"mac":"000C8A78AB62"})"));

    EXPECT_EQ(rig.fakes.discovery.calls.connections.at(0).memory,
              api::SpeakerMemory::Forget);
}

// uses-cert: stamp GOLD 4E0F-0F24-A597-448C
TEST(BluetoothConnect, ABadBodyConnectsNothing)
{
    Rig rig;

    for (const BadBody& bad : kBadConnects) {
        const auto response = post(rig.connect, bad.body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << bad.body;
        EXPECT_EQ(response.body, errorBody(bad.reason)) << bad.body;
    }
    EXPECT_TRUE(rig.fakes.discovery.calls.connections.empty());
}

// uses-cert: stamp GOLD E1B1-83DE-B462-E22F
TEST(BluetoothReconnect, TheSavedSpeakerIsAskedWithinTheDeadline)
{
    Rig rig;

    EXPECT_EQ(post(rig.reconnect).body, R"({"status":"connected"})");

    EXPECT_EQ(rig.fakes.discovery.calls.reconnections, 1U);
    EXPECT_EQ(rig.fakes.discovery.calls.deadlines.at(0),
              api::kBtConnectDeadline);
}

// uses-cert: stamp GOLD C479-1E36-5A4F-17B4
TEST(BluetoothLong, TheFailuresKeepTheLegacyTokens)
{
    Rig rig;
    rig.fakes.discovery.failure = api::PortFailure::Timeout;
    EXPECT_EQ(post(rig.scan).body, errorBody("at_timeout"));
    rig.fakes.discovery.failure = api::PortFailure::NotBooted;
    EXPECT_EQ(post(rig.reconnect).body, errorBody("not_booted"));
    rig.fakes.discovery.failure = api::PortFailure::Busy;

    const auto busy =
        post(rig.connect, R"({"mac":"000C8A78AB62"})");

    EXPECT_EQ(busy.status, HttpStatus::Conflict);
    EXPECT_EQ(busy.body, errorBody("busy"));
}

// uses-cert: stamp GOLD 402B-0ED3-6F88-8DE3
TEST(BluetoothLong, ARefusedCommandReachesNoPort)
{
    Rig rig;
    rig.fakes.gate.answer = commands::Verdict::Denied;

    for (api::ILongEndpoint* endpoint : std::to_array<api::ILongEndpoint*>(
             {&rig.on, &rig.off, &rig.scan, &rig.connect,
              &rig.reconnect})) {
        api_test::expectForbidden(post(*endpoint));
        EXPECT_EQ(rig.fakes.gate.asked,
                  commands::CommandId::BluetoothControl);
    }
    EXPECT_EQ(rig.fakes.control.writes, 0U);
    EXPECT_TRUE(rig.fakes.discovery.calls.deadlines.empty());
}
