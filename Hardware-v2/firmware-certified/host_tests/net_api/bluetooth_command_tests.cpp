// uses-cert: stamp-file GOLD 3EF6-A914-E0F8-68C1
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
// uses-cert: stamp GOLD EA5B-D8A0-9570-0A63
struct Fakes {
    api_test::FakeBluetoothState state;
    api_test::FakeBluetoothControl control;
    api_test::FakeSpeakerStore store;
    api_test::FakeCommandGate gate;
};

/// The three commands without a body.
// uses-cert: stamp GOLD D391-378C-5E57-2F59
struct Actions {
    // uses-cert: stamp GOLD D619-33A3-AC85-01F2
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
// uses-cert: stamp GOLD 61BE-EE9C-18E1-AFB4
struct Rig {
    Fakes fakes;
    Actions actions{fakes};
    api::AutoReconnectEndpoint attempts{fakes.control, fakes.gate};
    api::A2dpCodecEndpoint codec{fakes.state, fakes.control, fakes.gate};
    api::SavedSpeakerEndpoint speaker{fakes.store, fakes.gate};
};

// uses-cert: stamp GOLD 75CB-9D37-56DE-D4A1
boot::HttpResponse post(boot::IEndpoint& endpoint,
                        const std::string& body = std::string())
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

/// A refused body and its reason.
// uses-cert: stamp GOLD 7B02-BCBA-845A-130B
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
// uses-cert: stamp GOLD C1C7-5A28-0974-11D6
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

// uses-cert: stamp GOLD 7FA9-0A21-A6F7-6548
TEST(BluetoothActions, EachAsksItsCommandAndAnswersAsTheLegacy)
{
    Rig rig;

    EXPECT_EQ(post(rig.actions.pair).body, R"({"status":"pairing"})");
    EXPECT_EQ(post(rig.actions.stop).body, R"({"status":"idle"})");
    EXPECT_EQ(post(rig.actions.drop).body, R"({"status":"disconnected"})");

    EXPECT_EQ(rig.fakes.control.calls.pairings,
              (std::vector{api::PairingRequest::Start,
                           api::PairingRequest::Stop}));
    EXPECT_EQ(rig.fakes.control.calls.disconnects, 1U);
}

// uses-cert: stamp GOLD D56E-4367-C651-A71B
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

// uses-cert: stamp GOLD 3E9E-020F-4B17-C7C3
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

// uses-cert: stamp GOLD 483A-0A1A-6677-2967
TEST(AutoReconnect, ABadBodyReachesNoPort)
{
    Rig rig;

    expectRefused(rig.attempts, kBadTimes);

    EXPECT_TRUE(rig.fakes.control.calls.attempts.empty());
}

// uses-cert: stamp GOLD 9C7D-CE1E-47DB-2A8D
TEST(AutoReconnect, AFailureOfThePortIsAnswered)
{
    Rig rig;
    rig.fakes.control.failure = api::PortFailure::Timeout;

    EXPECT_EQ(post(rig.attempts, R"({"times":1})").body,
              R"({"status":"error","reason":"at_timeout"})");
}

// uses-cert: stamp GOLD 526F-9955-DF97-6531
TEST(CodecMask, SixtyThreeIsTheMostAndIsSaved)
{
    Rig rig;

    EXPECT_EQ(post(rig.codec, api_test::kEveryCodecBody).body, kSaved);

    ASSERT_EQ(rig.fakes.control.calls.masks.size(), 1U);
    EXPECT_EQ(rig.fakes.control.calls.masks[0].value(), api::kMaxCodecMask);
}

// uses-cert: stamp GOLD D707-DA4F-583D-7535
TEST(CodecMask, ABadBodyOrAFailureSavesNothingElse)
{
    Rig rig;
    expectRefused(rig.codec, kBadMasks);
    EXPECT_TRUE(rig.fakes.control.calls.masks.empty());
    rig.fakes.control.failure = api::PortFailure::Rejected;

    EXPECT_EQ(post(rig.codec, R"({"codec_mask":1})").body,
              R"({"status":"error","reason":"at_error"})");
}

// uses-cert: stamp GOLD 6026-320E-D79C-1C43
TEST(SavedSpeakerWrite, TheSpeakerIsSavedWithItsName)
{
    Rig rig;

    EXPECT_EQ(post(rig.speaker, kSpeakerBody).body, kSaved);

    ASSERT_TRUE(rig.fakes.store.speaker.has_value());
    EXPECT_EQ(rig.fakes.store.speaker->mac,
              core::MacAddress(api_test::kSpeakerMac));
    EXPECT_EQ(rig.fakes.store.speaker->name.text(), "Bose");
}

// uses-cert: stamp GOLD 63AA-4275-F782-071D
TEST(SavedSpeakerWrite, TheNameMayBeLeftOut)
{
    Rig rig;

    EXPECT_EQ(post(rig.speaker, R"({"mac":"000C8A78AB62"})").body, kSaved);

    ASSERT_TRUE(rig.fakes.store.speaker.has_value());
    EXPECT_EQ(rig.fakes.store.speaker->name.text(), "");
}

// uses-cert: stamp GOLD 67C8-E4CC-912E-DA12
TEST(SavedSpeakerWrite, ABadBodySavesNothing)
{
    Rig rig;

    expectRefused(rig.speaker, kBadSpeakers);

    EXPECT_EQ(rig.fakes.store.writes, 0U);
}

// uses-cert: stamp GOLD 8AFC-169A-1D5F-0B05
TEST(SavedSpeakerWrite, DeleteClearsIt)
{
    Rig rig;
    rig.fakes.store.speaker = api_test::boseSpeaker();

    const auto response =
        rig.speaker.handle(requestOf(HttpMethod::Delete));

    EXPECT_EQ(response.body, R"({"status":"ok","unpaired":true})");
    EXPECT_FALSE(rig.fakes.store.speaker.has_value());
}

// uses-cert: stamp GOLD FEFA-8AA4-D297-8960
TEST(SavedSpeakerWrite, DeleteSaysWhenThePairingIsNotConfirmedGone)
{
    Rig rig;
    rig.fakes.store.speaker = api_test::boseSpeaker();
    rig.fakes.store.unpairing = api::BtUnpairing::NotConfirmed;

    const auto response =
        rig.speaker.handle(requestOf(HttpMethod::Delete));

    EXPECT_EQ(response.body, R"({"status":"ok","unpaired":false})");
}

// uses-cert: stamp GOLD 0BDC-9B95-A310-7BD5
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

// uses-cert: stamp GOLD C674-9356-AC03-1A83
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

// uses-cert: stamp GOLD 54E6-D5F9-4C3A-4517
TEST(BluetoothCommands, AnotherMethodIsNotServed)
{
    Rig rig;

    api_test::expectNotServed(rig.actions.pair, HttpMethod::Get);
    api_test::expectNotServed(rig.attempts, HttpMethod::Get);
    api_test::expectNotServed(rig.codec, HttpMethod::Delete);
    api_test::expectNotServed(rig.speaker, HttpMethod::Put);
}
