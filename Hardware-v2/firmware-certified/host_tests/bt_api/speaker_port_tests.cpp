// uses-cert: stamp-file GOLD 1DF3-D1CE-0FDB-9EBF
/// @file
/// The contract of svc::ISpeakerListening at the border with the policy that
/// reads it: what the port gives when the module is not ready and when a
/// speaker is connected but paused.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "bt_api/speaker_listening_adapter.hpp"
#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using svc::SpeakerListening;

/// A published reading the test sets.
// uses-cert: stamp GOLD 20D6-258A-12A6-543E
class SetReading final : public boot::ISpeakerReading {
public:
    /// What is published.
    boot::SpeakerReading value{boot::SpeakerListening::Unknown,
                               bt1058_test::at(bt1058_test::kStartMs)};

    /// What was set.
    // uses-cert: stamp GOLD A7C8-B763-6AAA-DF57
    [[nodiscard]] boot::SpeakerReading reading() const noexcept override
    {
        return value;
    }
};

/// One board state and the state of the port it means.
// uses-cert: stamp GOLD 5B6D-C7B7-105B-D17B
struct Conversion {
    /// As the BT1058 task publishes it.
    boot::SpeakerListening board;
    /// As the services read it.
    SpeakerListening port;
};

/// Every state of the board.
constexpr auto kConversions = std::to_array<Conversion>(
    {{boot::SpeakerListening::Unknown, SpeakerListening::Unknown},
     {boot::SpeakerListening::NoSpeaker, SpeakerListening::NoSpeaker},
     {boot::SpeakerListening::Linked, SpeakerListening::Linked},
     {boot::SpeakerListening::Listening, SpeakerListening::Listening},
     {boot::SpeakerListening::Paused, SpeakerListening::Paused}});

/// Each board state gives its own state of the port, with its instant only
/// when it is known.
// uses-cert: stamp GOLD C29D-B190-E82F-3644
TEST(SpeakerAdapterTest, ConvertsEveryState)
{
    SetReading published;
    const bt_api::SpeakerListeningAdapter adapter{published};
    for (const Conversion& each : kConversions) {
        published.value.state = each.board;
        EXPECT_EQ(adapter.state(), each.port);
        EXPECT_EQ(adapter.since().has_value(),
                  each.port != SpeakerListening::Unknown);
    }
}

/// The port over the real service.
// uses-cert: stamp GOLD 8EB3-46B9-7553-C35E
class SpeakerPortContractTest : public bt1058_test::ServiceFixture {
protected:
    /// The module says this line, and one tick reads it.
    // uses-cert: stamp GOLD A9D3-4A3B-198A-2256
    void told(const std::string& line)
    {
        board_.log.incoming += line + "\r\n";
        step();
    }

    bt1058_test::ModuleModel model_;
    bt_api::SpeakerListeningAdapter adapter_{listening_};
    const svc::ISpeakerListening& port_ = adapter_;
};

/// Unknown is what a policy must not switch off for.
// uses-cert: stamp GOLD 7C5A-D841-0598-9D7A
TEST_F(SpeakerPortContractTest, AModuleNotReadyIsUnknown)
{
    EXPECT_EQ(port_.state(), SpeakerListening::Unknown);
    reachWaiting();
    EXPECT_EQ(port_.state(), SpeakerListening::Unknown);
    EXPECT_FALSE(port_.since());
}

/// A speaker that sends no event is never taken as paused, nor as gone.
// uses-cert: stamp GOLD C740-02BC-739F-9C4C
TEST_F(SpeakerPortContractTest, ASpeakerThatSendsNoEventIsListening)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=4");
    EXPECT_EQ(port_.state(), SpeakerListening::Listening);
}

/// Connected without audio, or paused, is a known state with its instant: a
/// policy on battery can count the time from it.
// uses-cert: stamp GOLD B663-E2E4-C92E-731E
TEST_F(SpeakerPortContractTest, ALinkedSpeakerNotListeningSaysSoAndSince)
{
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=3");
    EXPECT_EQ(port_.state(), SpeakerListening::Linked);
    EXPECT_EQ(port_.since(), bt1058_test::at(nowMs_));
    told("+A2DPSTAT=4");
    told("+CTPAUSE");
    const auto paused = bt1058_test::at(nowMs_);
    step();
    EXPECT_EQ(port_.state(), SpeakerListening::Paused);
    EXPECT_EQ(port_.since(), paused);
}

}  // namespace
