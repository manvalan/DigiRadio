// uses-cert: stamp-file GOLD 2738-AA94-6BA2-0C2C
/// @file
/// GET /api/bluetooth/status, paired, a2dp-codec and speaker.

#include <gtest/gtest.h>

#include <string>

#include "api/bluetooth_query_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_bluetooth_ports.hpp"

namespace {

using api_test::requestOf;
using boot::BtStatus;
using boot::HttpMethod;
using boot::HttpStatus;
using bt1058::A2dpState;

/// The fakes and the four endpoints over them.
// uses-cert: stamp GOLD 910F-14CF-7F74-CF89
struct Rig {
    api_test::FakeBluetoothState state;
    api_test::FakeSpeakerStore store;
    api_test::FakeCommandGate gate;
    api::BluetoothStatusEndpoint status{state, gate};
    api::PairedDevicesEndpoint paired{state, gate};
    api::A2dpCodecEndpoint codec{state, gate};
    api::SavedSpeakerEndpoint speaker{store, gate};
};

// uses-cert: stamp GOLD 88F5-006E-9C2C-FDF4
std::string get(boot::IEndpoint& endpoint)
{
    const auto response = endpoint.handle(requestOf(HttpMethod::Get));
    EXPECT_EQ(response.status, HttpStatus::Ok);
    return response.body;
}

/// A state name and the word the app reads.
// uses-cert: stamp GOLD A920-91F3-D2A2-BCEC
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
// uses-cert: stamp GOLD AE05-40C3-0D3C-C7D5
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

// uses-cert: stamp GOLD 4137-37DA-F6F8-A0B9
TEST(BluetoothStatus, AReadyModuleIsBootedAsTheLegacyWroteIt)
{
    Rig rig;
    rig.state.view = {BtStatus::Ready, api::PairingState::Open,
                      A2dpState::Streaming,
                      *bt1058::BtDeviceName::create("DigiRadio"),
                      api::ReconnectAttempts::fixed(
                          api_test::kReportedAttempts)};

    EXPECT_EQ(get(rig.status),
              R"({"booted":true,"pairing":true,"a2dp":"streaming",)"
              R"("device_name":"DigiRadio","auto_reconnect":3})");
}

// uses-cert: stamp GOLD 20F1-5C4F-B7DC-5374
TEST(BluetoothStatus, AModuleWithoutPowerIsNotBootedAndHasNoName)
{
    Rig rig;
    rig.state.view.module = BtStatus::AnalogOff;

    EXPECT_EQ(get(rig.status),
              R"({"booted":false,"pairing":false,"a2dp":"unknown",)"
              R"("device_name":"","auto_reconnect":0})");
}

// uses-cert: stamp GOLD 7D95-93C7-BC0F-F91A
TEST(BluetoothStatus, EveryA2dpStateHasItsWord)
{
    Rig rig;
    for (const Word& entry : kA2dpWords) {
        rig.state.view.a2dp = entry.state;
        const std::string member =
            std::string(R"("a2dp":")") + entry.word + '"';

        EXPECT_NE(get(rig.status).find(member), std::string::npos);
    }
}

// uses-cert: stamp GOLD ADA4-89FC-CDD1-7DEE
TEST(PairedDevices, TheListKeepsTheOrderAndEscapesTheNames)
{
    Rig rig;
    rig.state.devices = {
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

// uses-cert: stamp GOLD DFE3-6723-06FF-952C
TEST(PairedDevices, NoDeviceIsAnEmptyList)
{
    Rig rig;

    EXPECT_EQ(get(rig.paired), R"({"devices":[]})");
}

// uses-cert: stamp GOLD CEC9-1043-6BEB-609B
TEST(A2dpCodecQuery, EveryCodecHasItsLegacyWord)
{
    Rig rig;
    for (const CodecWord& entry : kCodecWords) {
        rig.state.negotiated = entry.codec;

        EXPECT_EQ(get(rig.codec),
                  std::string(R"({"codec":")") + entry.word + R"("})");
    }
}

// uses-cert: stamp GOLD 7891-341A-4915-AC09
TEST(SavedSpeaker, NoneSavedIsNotConfigured)
{
    Rig rig;

    EXPECT_EQ(get(rig.speaker), R"({"configured":false})");
}

// uses-cert: stamp GOLD B940-0C2A-16A2-40CC
TEST(SavedSpeaker, TheSavedOneIsShownWithItsName)
{
    Rig rig;
    rig.store.speaker = api_test::boseSpeaker();

    EXPECT_EQ(get(rig.speaker),
              R"({"configured":true,"mac":"000C8A78AB62","name":"Bose"})");
}

// uses-cert: stamp GOLD 58EB-0F9C-941A-49B3
TEST(BluetoothQueries, EveryFailureHasTheLegacyStatusAndToken)
{
    Rig rig;
    rig.state.failure = api::PortFailure::NotBooted;
    rig.store.failure = api::PortFailure::Timeout;
    const auto status = rig.status.handle(requestOf(HttpMethod::Get));
    const auto speaker = rig.speaker.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(status.status, HttpStatus::InternalError);
    EXPECT_EQ(status.body, R"({"status":"error","reason":"not_booted"})");
    EXPECT_EQ(speaker.status, HttpStatus::InternalError);
    EXPECT_EQ(speaker.body, R"({"status":"error","reason":"at_timeout"})");
}

// uses-cert: stamp GOLD 785C-A7CF-B89D-F904
TEST(BluetoothQueries, ARejectionIsAtErrorAndAnalogOffIs503)
{
    Rig rig;
    rig.state.failure = api::PortFailure::Rejected;
    const auto rejected = rig.paired.handle(requestOf(HttpMethod::Get));
    rig.state.failure = api::PortFailure::AnalogOff;
    const auto off = rig.codec.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(rejected.body, R"({"status":"error","reason":"at_error"})");
    EXPECT_EQ(off.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(off.body, R"({"status":"error","reason":"analog_off"})");
}

// uses-cert: stamp GOLD 41EA-4DBE-3FF6-CD1A
TEST(BluetoothQueries, ARefusedCommandReachesNoPort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    for (boot::IEndpoint* endpoint :
         std::to_array<boot::IEndpoint*>(
             {&rig.status, &rig.paired, &rig.codec, &rig.speaker})) {
        api_test::expectForbidden(
            endpoint->handle(requestOf(HttpMethod::Get)));
        EXPECT_EQ(rig.gate.asked, commands::CommandId::BluetoothRead);
    }
    EXPECT_EQ(rig.state.reads + rig.store.reads, 0U);
}

// uses-cert: stamp GOLD D682-0182-9265-001B
TEST(BluetoothQueries, AnotherMethodIsNotServed)
{
    Rig rig;

    api_test::expectNotServed(rig.status, HttpMethod::Post);
    api_test::expectNotServed(rig.paired, HttpMethod::Post);
    api_test::expectNotServed(rig.codec, HttpMethod::Put);
    api_test::expectNotServed(rig.speaker, HttpMethod::Put);
}

// uses-cert: stamp GOLD F9FD-CDD5-812A-4FA2
TEST(BtPeerName, ControlBytesAndOverLongNamesAreRefused)
{
    const std::string longest(api_test::kLongestPeerName, 'n');

    EXPECT_TRUE(api::BtPeerName::make(longest).has_value());
    EXPECT_FALSE(api::BtPeerName::make(longest + "n").has_value());
    EXPECT_FALSE(api::BtPeerName::make("a\nb").has_value());
}
