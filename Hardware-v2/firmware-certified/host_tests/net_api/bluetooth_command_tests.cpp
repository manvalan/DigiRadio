// uses-cert: stamp-file GOLD 141D-43B9-A706-BAD5
/// @file
/// POST /api/bluetooth/pair, pair/stop, disconnect, auto-reconnect and
/// a2dp-codec, and POST and DELETE /api/bluetooth/speaker.

#include <gtest/gtest.h>

#include <string>

#include "api/bluetooth_command_endpoints.hpp"
#include "api/bluetooth_setting_endpoints.hpp"
#include "bluetooth_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_bluetooth_control.hpp"
#include "fake_bluetooth_ports.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kSpeakerBody[] =
    R"({"mac":"000c8a78ab62","name":"Bose"})";
constexpr char kSaved[] = R"({"status":"saved"})";

/// The fakes under the endpoints.
// uses-cert: stamp GOLD DDE6-ED5D-44AF-AB4C
struct Fakes {
    api_test::FakeBluetoothState state;
    api_test::FakeBluetoothControl control;
    api_test::FakeSpeakerStore store;
    api_test::FakeCommandGate gate;
};

/// The three commands without a body.
// uses-cert: stamp GOLD 1646-951D-BA3D-B4C0
struct Actions {
    // uses-cert: stamp GOLD F06B-5827-F4C4-7563
    explicit Actions(Fakes& fakes)
        : pair(fakes.control, fakes.gate, api::BtAction::Pair),
          stop(fakes.control, fakes.gate, api::BtAction::StopPairing),
          drop(fakes.control, fakes.gate, api::BtAction::Disconnect)
    {
    }

    api::BtActionEndpoint pair;
    api::BtActionEndpoint stop;
    api::BtActionEndpoint drop;
};

/// The fakes and the endpoints that change the module or the store.
// uses-cert: stamp GOLD 768E-0C2A-DC63-A24C
struct Rig {
    Fakes fakes;
    Actions actions{fakes};
    api::AutoReconnectEndpoint attempts{fakes.control, fakes.gate};
    api::A2dpCodecEndpoint codec{fakes.state, fakes.control, fakes.gate};
    api::SavedSpeakerEndpoint speaker{fakes.store, fakes.gate};
};

// uses-cert: stamp GOLD 1582-44ED-AFDD-1DCE
boot::HttpResponse post(boot::IEndpoint& endpoint,
                        const std::string& body = std::string())
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

/// A refused body and its reason.
// uses-cert: stamp GOLD BD4C-D33F-5178-AAC4
struct BadBody {
    const char* body;
    const char* reason;
};

constexpr auto kBadSpeakers = std::to_array<BadBody>({
    {"", "invalid_json"},
    {"mac", "invalid_json"},
    {"{}", "missing_field"},
    {R"({"mac":7})", "invalid_json"},
    {R"({"mac":"000C8A78AB6"})", "invalid_json"},
    {R"({"mac":"000C8A78AB6G"})", "invalid_json"},
    {R"({"mac":"00:0C:8A:78:AB:62"})", "invalid_json"},
    {R"({"mac":"000C8A78AB62","name":7})", "invalid_json"},
    {R"({"mac":"000C8A78AB62","name":"a\nb"})", "invalid_json"},
});

constexpr auto kBadTimes = std::to_array<BadBody>({
    {"", "invalid_json"},
    {"{}", "missing_field"},
    {R"({"times":16})", "invalid_json"},
    {R"({"times":-1})", "invalid_json"},
    {R"({"times":"3"})", "invalid_json"},
});

constexpr auto kBadMasks = std::to_array<BadBody>({
    {"", "invalid_json"},
    {"{}", "missing_field"},
    {R"({"codec_mask":64})", "invalid_json"},
    {R"({"codec_mask":-1})", "invalid_json"},
    {R"({"codec_mask":1.5})", "invalid_json"},
});

template <typename Bodies>
// uses-cert: stamp GOLD 6FCD-9063-5727-EABA
void expectRefused(boot::IEndpoint& endpoint, const Bodies& bodies)
{
    for (const BadBody& bad : bodies) {
        const auto response = post(endpoint, bad.body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << bad.body;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") +
                      bad.reason + R"("})") << bad.body;
    }
}

}  // namespace

// uses-cert: stamp GOLD 7648-0DD5-9279-ADCD
TEST(BluetoothActions, EachAsksItsCommandAndAnswersItsStatus)
{
    Rig rig;

    EXPECT_EQ(post(rig.actions.pair).body, R"({"status":"pairing"})");
    EXPECT_EQ(post(rig.actions.stop).body, R"({"status":"idle"})");
    EXPECT_EQ(post(rig.actions.drop).body, R"({"status":"ok"})");

    EXPECT_EQ(rig.fakes.control.calls.pairings,
              (std::vector{api::PairingRequest::Start,
                           api::PairingRequest::Stop}));
    EXPECT_EQ(rig.fakes.control.calls.disconnects, 1U);
}

// uses-cert: stamp GOLD 9940-F82F-D286-6A3D
TEST(BluetoothActions, AFailureIsTheLegacyOne)
{
    Rig rig;
    rig.fakes.control.failure = api::PortFailure::NotBooted;
    const auto silent = post(rig.actions.pair);
    rig.fakes.control.failure = api::PortFailure::AnalogOff;
    const auto off = post(rig.actions.drop);

    EXPECT_EQ(silent.status, HttpStatus::InternalError);
    EXPECT_EQ(silent.body, R"({"status":"error","reason":"not_booted"})");
    EXPECT_EQ(off.status, HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD BCF9-098C-698C-084B
TEST(AutoReconnect, FifteenIsTheMostAndIsSaved)
{
    Rig rig;

    EXPECT_EQ(post(rig.attempts, api_test::kMostAttemptsBody).body, kSaved);
    EXPECT_EQ(post(rig.attempts, R"({"times":0})").body, kSaved);

    ASSERT_EQ(rig.fakes.control.calls.attempts.size(), 2U);
    EXPECT_EQ(rig.fakes.control.calls.attempts[0].value(),
              api::kMaxReconnectAttempts);
    EXPECT_EQ(rig.fakes.control.calls.attempts[1].value(), 0);
}

// uses-cert: stamp GOLD 6329-315A-C8A2-F128
TEST(AutoReconnect, ABadBodyReachesNoPort)
{
    Rig rig;

    expectRefused(rig.attempts, kBadTimes);

    EXPECT_TRUE(rig.fakes.control.calls.attempts.empty());
}

// uses-cert: stamp GOLD FD80-CA6D-6EE5-8A33
TEST(AutoReconnect, AFailureOfThePortIsAnswered)
{
    Rig rig;
    rig.fakes.control.failure = api::PortFailure::Timeout;

    EXPECT_EQ(post(rig.attempts, R"({"times":1})").body,
              R"({"status":"error","reason":"at_timeout"})");
}

// uses-cert: stamp GOLD 6151-C731-2515-A496
TEST(CodecMask, SixtyThreeIsTheMostAndIsSaved)
{
    Rig rig;

    EXPECT_EQ(post(rig.codec, api_test::kEveryCodecBody).body, kSaved);

    ASSERT_EQ(rig.fakes.control.calls.masks.size(), 1U);
    EXPECT_EQ(rig.fakes.control.calls.masks[0].value(), api::kMaxCodecMask);
}

// uses-cert: stamp GOLD 75EF-0C77-F9FB-77FE
TEST(CodecMask, ABadBodyOrAFailureSavesNothingElse)
{
    Rig rig;
    expectRefused(rig.codec, kBadMasks);
    EXPECT_TRUE(rig.fakes.control.calls.masks.empty());
    rig.fakes.control.failure = api::PortFailure::Rejected;

    EXPECT_EQ(post(rig.codec, R"({"codec_mask":1})").body,
              R"({"status":"error","reason":"at_error"})");
}

// uses-cert: stamp GOLD 6AAB-3F16-BDAF-3936
TEST(SavedSpeakerWrite, TheSpeakerIsSavedWithItsName)
{
    Rig rig;

    EXPECT_EQ(post(rig.speaker, kSpeakerBody).body, kSaved);

    ASSERT_TRUE(rig.fakes.store.speaker.has_value());
    EXPECT_EQ(rig.fakes.store.speaker->mac,
              core::MacAddress(api_test::kSpeakerMac));
    EXPECT_EQ(rig.fakes.store.speaker->name.text(), "Bose");
}

// uses-cert: stamp GOLD E1B9-01FF-257E-49FF
TEST(SavedSpeakerWrite, TheNameMayBeLeftOut)
{
    Rig rig;

    EXPECT_EQ(post(rig.speaker, R"({"mac":"000C8A78AB62"})").body, kSaved);

    ASSERT_TRUE(rig.fakes.store.speaker.has_value());
    EXPECT_EQ(rig.fakes.store.speaker->name.text(), "");
}

// uses-cert: stamp GOLD 69E3-F716-1DE9-0DEF
TEST(SavedSpeakerWrite, ABadBodySavesNothing)
{
    Rig rig;

    expectRefused(rig.speaker, kBadSpeakers);

    EXPECT_EQ(rig.fakes.store.writes, 0U);
}

// uses-cert: stamp GOLD 7F07-3D72-9248-16AE
TEST(SavedSpeakerWrite, DeleteClearsIt)
{
    Rig rig;
    rig.fakes.store.speaker = api_test::boseSpeaker();

    const auto response =
        rig.speaker.handle(requestOf(HttpMethod::Delete));

    EXPECT_EQ(response.body, R"({"status":"ok","unpaired":true})");
    EXPECT_FALSE(rig.fakes.store.speaker.has_value());
}

// uses-cert: stamp GOLD 3536-36C1-8AB4-A41E
TEST(SavedSpeakerWrite, DeleteSaysWhenThePairingIsNotConfirmedGone)
{
    Rig rig;
    rig.fakes.store.speaker = api_test::boseSpeaker();
    rig.fakes.store.unpairing = api::BtUnpairing::NotConfirmed;

    const auto response =
        rig.speaker.handle(requestOf(HttpMethod::Delete));

    EXPECT_EQ(response.body, R"({"status":"ok","unpaired":false})");
}

// uses-cert: stamp GOLD 90C1-5D5C-CFE3-8E65
TEST(SavedSpeakerWrite, AStoreThatFailsIsSaid)
{
    Rig rig;
    rig.fakes.store.failure = api::PortFailure::StoreFailed;

    const auto saved = post(rig.speaker, kSpeakerBody);
    const auto cleared =
        rig.speaker.handle(requestOf(HttpMethod::Delete));

    EXPECT_EQ(saved.status, HttpStatus::InternalError);
    EXPECT_EQ(saved.body, R"({"status":"error","reason":"store_failed"})");
    EXPECT_EQ(cleared.body, saved.body);
}

// uses-cert: stamp GOLD CFBC-7CC9-274C-166B
TEST(BluetoothCommands, ARefusedCommandReachesNoPort)
{
    Rig rig;
    rig.fakes.gate.answer = commands::Verdict::Denied;

    for (boot::IEndpoint* endpoint : std::to_array<boot::IEndpoint*>(
             {&rig.actions.pair, &rig.actions.stop, &rig.actions.drop,
              &rig.attempts, &rig.codec, &rig.speaker})) {
        api_test::expectForbidden(post(*endpoint, kSpeakerBody));
        EXPECT_EQ(rig.fakes.gate.asked, commands::CommandId::BluetoothControl);
    }
    api_test::expectForbidden(
        rig.speaker.handle(requestOf(HttpMethod::Delete)));
    EXPECT_EQ(rig.fakes.control.writes + rig.fakes.store.writes, 0U);
}

// uses-cert: stamp GOLD 5078-197E-B8FE-F585
TEST(BluetoothCommands, AnotherMethodIsNotServed)
{
    Rig rig;

    api_test::expectNotServed(rig.actions.pair, HttpMethod::Get);
    api_test::expectNotServed(rig.attempts, HttpMethod::Get);
    api_test::expectNotServed(rig.codec, HttpMethod::Delete);
    api_test::expectNotServed(rig.speaker, HttpMethod::Put);
}
