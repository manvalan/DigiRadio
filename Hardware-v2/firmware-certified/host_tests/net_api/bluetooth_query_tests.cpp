// uses-cert: stamp-file GOLD B8E1-A161-BFD3-6AB5
/// @file
/// GET /api/bluetooth/status, paired, a2dp-codec and speaker.

#include <gtest/gtest.h>

#include "api/bluetooth_codec.hpp"

#include <string>

#include "api/bluetooth_query_endpoints.hpp"
#include "api/bluetooth_setting_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_bluetooth_control.hpp"
#include "fake_bluetooth_ports.hpp"

namespace {

using api_test::requestOf;
using boot::BtStatus;
using boot::HttpMethod;
using boot::HttpStatus;
using bt1058::A2dpState;

/// The fakes under the endpoints.
// uses-cert: stamp GOLD ECBA-9189-69E2-F514
struct Fakes {
    api_test::FakeBluetoothState state;
    api_test::FakeBluetoothControl control;
    api_test::FakeSpeakerStore store;
    api_test::FakeCommandGate gate;
};

/// The fakes and the four endpoints over them.
// uses-cert: stamp GOLD BD6B-F124-443C-CCFA
struct Rig {
    Fakes fakes;
    api::BluetoothStatusEndpoint status{fakes.state, fakes.gate};
    api::PairedDevicesEndpoint paired{fakes.state, fakes.gate};
    api::A2dpCodecEndpoint codec{fakes.state, fakes.control, fakes.gate};
    api::SavedSpeakerEndpoint speaker{fakes.store, fakes.gate};
};

// uses-cert: stamp GOLD F759-7A09-D0E2-2F14
std::string get(boot::IEndpoint& endpoint)
{
    const auto response = endpoint.handle(requestOf(HttpMethod::Get));
    EXPECT_EQ(response.status, HttpStatus::Ok);
    return response.body;
}

/// A state name and the word the app reads.
// uses-cert: stamp GOLD D3AB-5AA7-1524-9AD8
struct Word {
    A2dpState state;
    const char* word;
};

constexpr auto kA2dpWords = std::to_array<Word>({
    {A2dpState::Unknown, "unknown"},
    {A2dpState::Unsupported, "unsupported"},
    {A2dpState::Standby, "standby"},
    {A2dpState::Connecting, "connecting"},
    {A2dpState::Connected, "connected"},
    {A2dpState::Streaming, "streaming"},
    {A2dpState::Paused, "paused"},
});

/// A codec and the word the app reads.
// uses-cert: stamp GOLD F95B-5843-4365-74E7
struct CodecWord {
    api::A2dpCodec codec;
    const char* word;
};

constexpr auto kCodecWords = std::to_array<CodecWord>({
    {api::A2dpCodec::Unknown, "unknown"},
    {api::A2dpCodec::Sbc, "sbc"},
    {api::A2dpCodec::Aptx, "aptx"},
    {api::A2dpCodec::AptxHd, "aptx-hd"},
    {api::A2dpCodec::AptxLl, "aptx-ll"},
    {api::A2dpCodec::AptxAdaptive, "aptx-adaptive"},
});

}  // namespace

// uses-cert: stamp GOLD AE8B-2F34-0C5E-CE55
TEST(BluetoothStatus, AReadyModuleIsBootedAsTheLegacyWroteIt)
{
    Rig rig;
    rig.fakes.state.view = {BtStatus::Ready, api::PairingState::Open,
                      A2dpState::Streaming,
                      *bt1058::BtDeviceName::create("DigiRadio"),
                      api::ReconnectAttempts::fixed(
                          api_test::kReportedAttempts)};

    EXPECT_EQ(get(rig.status),
              R"({"booted":true,"pairing":true,"a2dp":"streaming",)"
              R"("device_name":"DigiRadio","auto_reconnect":3,"job":"none"})");
}

// uses-cert: stamp GOLD 5643-F740-E186-2EA1
TEST(BluetoothStatus, AModuleWithoutPowerIsNotBootedAndHasNoName)
{
    Rig rig;
    rig.fakes.state.view.module = BtStatus::AnalogOff;

    EXPECT_EQ(get(rig.status),
              R"({"booted":false,"pairing":false,"a2dp":"unknown",)"
              R"("device_name":"","auto_reconnect":0,"job":"none"})");
}

// uses-cert: stamp GOLD 58A7-B7BC-0E0A-DFBE
TEST(BluetoothStatus, EveryA2dpStateHasItsWord)
{
    Rig rig;
    for (const Word& entry : kA2dpWords) {
        rig.fakes.state.view.a2dp = entry.state;
        const std::string member =
            std::string(R"("a2dp":")") + entry.word + '"';

        EXPECT_NE(get(rig.status).find(member), std::string::npos);
    }
}

// uses-cert: stamp GOLD AD5F-5577-57EC-65AC
TEST(PairedDevices, TheListKeepsTheOrderAndEscapesTheNames)
{
    Rig rig;
    rig.fakes.state.devices = {
        {api::BtDeviceIndex(api_test::kPairedIndex),
         core::MacAddress(api_test::kSpeakerMac),
         *api::BtPeerName::make(R"(Sala "A")")},
        {api::BtDeviceIndex(api_test::kSecondIndex),
         core::MacAddress(api_test::kSpeakerMac),
         *api::BtPeerName::make("")}};

    EXPECT_EQ(get(rig.paired),
              R"({"devices":[{"index":1,"mac":"000C8A78AB62",)"
              R"("name":"Sala \"A\""},)"
              R"({"index":2,"mac":"000C8A78AB62","name":""}]})");
}

// uses-cert: stamp GOLD FBFE-48AB-A945-4C1F
TEST(PairedDevices, NoDeviceIsAnEmptyList)
{
    Rig rig;

    EXPECT_EQ(get(rig.paired), R"({"devices":[]})");
}

// uses-cert: stamp GOLD 5615-7068-BAE4-DD51
TEST(A2dpCodecQuery, EveryCodecHasItsLegacyWord)
{
    Rig rig;
    for (const CodecWord& entry : kCodecWords) {
        rig.fakes.state.negotiated = entry.codec;

        EXPECT_EQ(get(rig.codec),
                  std::string(R"({"codec":")") + entry.word + R"("})");
    }
}

// uses-cert: stamp GOLD B3DA-23C4-236F-44DF
TEST(BluetoothStatusJob, TellsTheLongOperationUnderWay)
{
    api::BtStatusView view;
    view.job = api::BtJobView::Connect;
    EXPECT_NE(api::serializeBtStatus(view).find(R"("job":"connect")"),
              std::string::npos);
    view.job = api::BtJobView::Scan;
    EXPECT_NE(api::serializeBtStatus(view).find(R"("job":"scan")"),
              std::string::npos);
}

// uses-cert: stamp GOLD 29D8-CEBB-9B67-EBC5
TEST(SavedSpeaker, NoneSavedIsNotConfigured)
{
    Rig rig;

    EXPECT_EQ(get(rig.speaker), R"({"configured":false})");
}

// uses-cert: stamp GOLD F4D3-138E-573D-4325
TEST(SavedSpeaker, TheSavedOneIsShownWithItsName)
{
    Rig rig;
    rig.fakes.store.speaker = api_test::boseSpeaker();

    EXPECT_EQ(get(rig.speaker),
              R"({"configured":true,"mac":"000C8A78AB62","name":"Bose"})");
}

// uses-cert: stamp GOLD C9E5-A826-837B-6827
TEST(BluetoothQueries, NotBootedIsAConflictAndATimeoutStaysAFault)
{
    Rig rig;
    rig.fakes.state.failure = api::PortFailure::NotBooted;
    rig.fakes.store.failure = api::PortFailure::Timeout;
    const auto status = rig.status.handle(requestOf(HttpMethod::Get));
    const auto speaker = rig.speaker.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(status.status, HttpStatus::Conflict);
    EXPECT_EQ(status.body, R"({"status":"error","reason":"not_booted"})");
    EXPECT_EQ(speaker.status, HttpStatus::InternalError);
    EXPECT_EQ(speaker.body, R"({"status":"error","reason":"at_timeout"})");
}

// uses-cert: stamp GOLD 0C72-93A8-76AE-1904
TEST(BluetoothQueries, ARejectionIsAtErrorAndAnalogOffIs503)
{
    Rig rig;
    rig.fakes.state.failure = api::PortFailure::Rejected;
    const auto rejected = rig.paired.handle(requestOf(HttpMethod::Get));
    rig.fakes.state.failure = api::PortFailure::AnalogOff;
    const auto off = rig.codec.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(rejected.status, HttpStatus::InternalError);
    EXPECT_EQ(rejected.body, R"({"status":"error","reason":"at_error"})");
    EXPECT_EQ(off.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(off.body, R"({"status":"error","reason":"analog_off"})");
}

// uses-cert: stamp GOLD F573-F2FE-07C8-E16F
TEST(BluetoothQueries, ARefusedCommandReachesNoPort)
{
    Rig rig;
    rig.fakes.gate.answer = commands::Verdict::Denied;

    for (boot::IEndpoint* endpoint :
         std::to_array<boot::IEndpoint*>(
             {&rig.status, &rig.paired, &rig.codec, &rig.speaker})) {
        api_test::expectForbidden(
            endpoint->handle(requestOf(HttpMethod::Get)));
        EXPECT_EQ(rig.fakes.gate.asked, commands::CommandId::BluetoothRead);
    }
    EXPECT_EQ(rig.fakes.state.reads + rig.fakes.store.reads, 0U);
    EXPECT_EQ(rig.fakes.control.writes + rig.fakes.store.writes, 0U);
}

// uses-cert: stamp GOLD B2DD-09D6-44FD-1011
TEST(BluetoothQueries, NoQueryAsksTheModuleAnything)
{
    Rig rig;
    for (boot::IEndpoint* endpoint :
         std::to_array<boot::IEndpoint*>(
             {&rig.status, &rig.paired, &rig.codec, &rig.speaker})) {
        static_cast<void>(get(*endpoint));
    }

    EXPECT_EQ(rig.fakes.control.writes + rig.fakes.store.writes, 0U);
}

// uses-cert: stamp GOLD 9BFC-A236-86B4-FC5B
TEST(BluetoothQueries, AnotherMethodIsNotServed)
{
    Rig rig;

    api_test::expectNotServed(rig.status, HttpMethod::Post);
    api_test::expectNotServed(rig.paired, HttpMethod::Post);
    api_test::expectNotServed(rig.codec, HttpMethod::Put);
    api_test::expectNotServed(rig.speaker, HttpMethod::Put);
}

// uses-cert: stamp GOLD 5AF2-C534-4633-706C
TEST(BtPeerName, ControlBytesAndOverLongNamesAreRefused)
{
    const std::string longest(api_test::kLongestPeerName, 'n');

    EXPECT_TRUE(api::BtPeerName::make(longest).has_value());
    EXPECT_FALSE(api::BtPeerName::make(longest + "n").has_value());
    EXPECT_FALSE(api::BtPeerName::make("a\nb").has_value());
}
