// uses-cert: stamp-file GOLD 29E1-5042-FF2B-BFB2
/// @file
/// Whether the speaker is listening: the lines, the table, the cell and the
/// service.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "bt1058/bt_speaker_listening.hpp"
#include "bt1058/bt_stream_record.hpp"
#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::A2dpState;
using bt1058::PlayIntent;
using bt1058::SpeakerListening;
using bt1058_test::at;
using bt1058_test::kHeardMs;
using bt1058_test::kLastHeardMs;
using bt1058_test::kLaterHeardMs;

/// What the line asks.
// uses-cert: stamp GOLD B6BD-A07F-7640-8B50
std::optional<PlayIntent> asked(std::string_view line)
{
    return bt1058::playIntentOf(bt1058::parseBtLine(line));
}

/// Gives the line to the intent.
// uses-cert: stamp GOLD 368A-6A07-D8FC-7FD9
void hear(bt1058::SpeakerIntent& intent, std::string_view line)
{
    intent.onEvent(bt1058::parseBtLine(line));
}

// uses-cert: stamp GOLD 6C86-A091-05C2-60ED
TEST(SpeakerIntentTest, ReadsTheRemoteKeysOfTheSpeaker)
{
    EXPECT_EQ(asked("+CTPLAY"), PlayIntent::Play);
    EXPECT_EQ(asked("+CTPAUSE"), PlayIntent::Pause);
    EXPECT_EQ(asked("+CTSTOP\r"), PlayIntent::Pause);
    EXPECT_EQ(asked("+CTPAUSE=1"), PlayIntent::Pause);
    EXPECT_EQ(asked("+CTVOLUP"), std::nullopt);
    EXPECT_EQ(asked("OK"), std::nullopt);
}

// uses-cert: stamp GOLD A5E9-F1AB-BD1E-8C02
TEST(SpeakerIntentTest, ReadsPlayStatusAndIgnoresOtherValues)
{
    EXPECT_EQ(asked("+PLAYSTAT=1"), PlayIntent::Play);
    EXPECT_EQ(asked("+PLAYSTAT=0"), PlayIntent::Pause);
    EXPECT_EQ(asked("+PLAYSTAT=2"), PlayIntent::Pause);
    for (const auto* line : {"+PLAYSTAT=3", "+PLAYSTAT=4", "+PLAYSTAT=9",
                             "+PLAYSTAT=x", "+PLAYSTAT="}) {
        EXPECT_EQ(asked(line), std::nullopt) << line;
    }
}

// uses-cert: stamp GOLD 450E-C41A-AF19-8A8E
TEST(SpeakerIntentTest, KeepsTheLastIntentHeard)
{
    bt1058::SpeakerIntent intent;
    EXPECT_EQ(intent.intent(), PlayIntent::None);
    hear(intent, "+CTPAUSE");
    hear(intent, "+MODCFG=1");
    hear(intent, "+PLAYSTAT=7");
    EXPECT_EQ(intent.intent(), PlayIntent::Pause);
    hear(intent, "+PLAYSTAT=1");
    EXPECT_EQ(intent.intent(), PlayIntent::Play);
}

// uses-cert: stamp GOLD 56A4-FB3D-5BB0-2845
TEST(SpeakerIntentTest, ForgetsWhenTheLinkDrops)
{
    for (const A2dpState up : {A2dpState::Connected, A2dpState::Streaming}) {
        for (const A2dpState down :
             {A2dpState::Standby, A2dpState::Connecting,
              A2dpState::Unsupported, A2dpState::Unknown}) {
            bt1058::SpeakerIntent intent;
            intent.seeLink(up);
            hear(intent, "+CTPAUSE");
            intent.seeLink(down);
            EXPECT_EQ(intent.intent(), PlayIntent::None);
        }
    }
}

// uses-cert: stamp GOLD 07BA-9B2A-4854-5D17
TEST(SpeakerIntentTest, KeepsItWhileTheLinkLastsOrIsNotYetTold)
{
    bt1058::SpeakerIntent intent;
    hear(intent, "+CTPAUSE");
    intent.seeLink(A2dpState::Standby);
    intent.seeLink(A2dpState::Connected);
    intent.seeLink(A2dpState::Streaming);
    intent.seeLink(A2dpState::Connected);
    EXPECT_EQ(intent.intent(), PlayIntent::Pause);
}

/// The states of the speaker for the intents None, Play and Pause.
using ByIntent = std::array<SpeakerListening, std::size_t{2} + 1>;

/// Every intent, in the order of ByIntent.
constexpr auto kIntents = std::to_array<PlayIntent>(
    {PlayIntent::None, PlayIntent::Play, PlayIntent::Pause});

/// The same state whatever the intent.
// uses-cert: stamp GOLD C14B-F026-70CA-088A
constexpr ByIntent every(SpeakerListening one) { return {one, one, one}; }

/// The whole table: each A2DP state with each intent.
constexpr auto kTable = std::to_array<std::pair<A2dpState, ByIntent>>(
    {{A2dpState::Unknown, every(SpeakerListening::Unknown)},
     {A2dpState::Unsupported, every(SpeakerListening::NoSpeaker)},
     {A2dpState::Standby, every(SpeakerListening::NoSpeaker)},
     {A2dpState::Connecting, every(SpeakerListening::NoSpeaker)},
     {A2dpState::Connected, every(SpeakerListening::Linked)},
     {A2dpState::Paused, every(SpeakerListening::Linked)},
     {A2dpState::Streaming,
      {SpeakerListening::Listening, SpeakerListening::Listening,
       SpeakerListening::Paused}}});

// uses-cert: stamp GOLD 8D88-2A59-5FE9-C04E
TEST(SpeakerListeningTest, FollowsTheLinkAndTheLastIntent)
{
    for (const auto& [link, expected] : kTable) {
        for (std::size_t index = 0; index < kIntents.size(); ++index) {
            EXPECT_EQ(bt1058::speakerListeningOf(link, kIntents[index]),
                      expected[index])
                << static_cast<int>(link) << ' ' << index;
        }
    }
}

// uses-cert: stamp GOLD 7E5D-B36A-1210-7185
TEST(BtListeningCellTest, StartsUnknown)
{
    const bt1058::BtListeningCell cell;
    EXPECT_EQ(cell.reading().state, SpeakerListening::Unknown);
}

// uses-cert: stamp GOLD BD48-F19F-4037-F3AD
TEST(BtListeningCellTest, SinceMovesOnlyWithTheState)
{
    bt1058::BtListeningCell cell;
    cell.publish(SpeakerListening::Linked, at(kHeardMs));
    cell.publish(SpeakerListening::Linked, at(kLaterHeardMs));
    EXPECT_EQ(cell.reading().state, SpeakerListening::Linked);
    EXPECT_EQ(cell.reading().since, at(kHeardMs));
    cell.publish(SpeakerListening::Listening, at(kLastHeardMs));
    EXPECT_EQ(cell.reading().since, at(kLastHeardMs));
}

// uses-cert: stamp GOLD 6F9E-6800-A4C7-93CF
TEST(BtListeningCellTest, KeepsAnUptimePastThirtyTwoBits)
{
    bt1058::BtListeningCell cell;
    cell.publish(SpeakerListening::Paused, at(bt1058_test::kLongUptimeMs));
    EXPECT_EQ(cell.reading().state, SpeakerListening::Paused);
    EXPECT_EQ(cell.reading().since, at(bt1058_test::kLongUptimeMs));
}

// uses-cert: stamp GOLD E590-42C1-6E79-6B30
TEST(BtListeningCellTest, AReaderAlwaysSeesAStateWithItsOwnInstant)
{
    bt1058::BtListeningCell cell;
    std::thread writer([&cell] {
        for (std::int64_t turn = 1; turn <= bt1058_test::kRacePublications;
             ++turn) {
            cell.publish(turn % 2 == 0 ? SpeakerListening::Linked
                                       : SpeakerListening::Listening,
                         at(turn));
        }
    });
    for (std::int64_t turn = 0; turn < bt1058_test::kRacePublications;
         ++turn) {
        const bt1058::SpeakerReading seen = cell.reading();
        if (seen.state != SpeakerListening::Unknown) {
            const bool even = seen.since.fromOrigin().value() % 2 == 0;
            EXPECT_EQ(even, seen.state == SpeakerListening::Linked);
        }
    }
    writer.join();
}

// uses-cert: stamp GOLD 6308-89FA-AB7A-1648
TEST(SpeakerStreamTest, CountsAPlayStatusOutOfRange)
{
    bt1058::BtStreamRecord record;
    record.onEvent(bt1058::parseBtLine("+PLAYSTAT=1"));
    record.onEvent(bt1058::parseBtLine("+PLAYSTAT=2"));
    EXPECT_EQ(record.report().discarded, 0);
    record.onEvent(bt1058::parseBtLine("+PLAYSTAT=3"));
    record.onEvent(bt1058::parseBtLine("+PLAYSTAT=x"));
    EXPECT_EQ(record.report().discarded, 2);
}

/// The service with a module that told its link state.
// uses-cert: stamp GOLD 6E04-6DB8-5313-75A4
class SpeakerServiceTest : public bt1058_test::ServiceFixture {
protected:
    /// Powers the module and lets the settings end.
    // uses-cert: stamp GOLD D42A-4D4C-4715-EB23
    void SetUp() override
    {
        startWith(model_, bt1058_test::kSettleSteps);
    }

    /// The module says this line, and one tick reads it.
    // uses-cert: stamp GOLD 2BF3-EDF6-7200-07B7
    void told(const std::string& line)
    {
        board_.log.incoming += line + "\r\n";
        step();
    }

    /// What is published.
    // uses-cert: stamp GOLD 85F3-1930-F399-D9A9
    SpeakerListening heard() const
    {
        return listening_.reading().state;
    }

    bt1058_test::ModuleModel model_;
};

// uses-cert: stamp GOLD 837E-A2A2-7CBB-288E
TEST_F(SpeakerServiceTest, PublishesWhatTheSpeakerDoes)
{
    told("+A2DPSTAT=1");
    EXPECT_EQ(heard(), SpeakerListening::NoSpeaker);
    told("+A2DPSTAT=3");
    EXPECT_EQ(heard(), SpeakerListening::Linked);
    told("+A2DPSTAT=4");
    EXPECT_EQ(heard(), SpeakerListening::Listening);
    told("+CTPAUSE");
    EXPECT_EQ(heard(), SpeakerListening::Paused);
    told("+CTPLAY");
    EXPECT_EQ(heard(), SpeakerListening::Listening);
}

// uses-cert: stamp GOLD 9ACA-6EBE-781E-2068
TEST_F(SpeakerServiceTest, ADroppedLinkForgetsThePause)
{
    told("+A2DPSTAT=4");
    told("+CTSTOP");
    told("+A2DPSTAT=1");
    told("+A2DPSTAT=4");
    EXPECT_EQ(heard(), SpeakerListening::Listening);
}

// uses-cert: stamp GOLD 16A9-0EC1-96CF-D587
TEST_F(SpeakerServiceTest, SinceStaysWhileTheStateStays)
{
    told("+A2DPSTAT=4");
    const auto since = listening_.reading().since;
    EXPECT_EQ(since, at(nowMs_));
    step();
    told("+CTPLAY");
    EXPECT_EQ(listening_.reading().since, since);
    told("+CTPAUSE");
    EXPECT_EQ(listening_.reading().since, at(nowMs_));
}

// uses-cert: stamp GOLD 6935-585C-A819-15F6
TEST_F(SpeakerServiceTest, AModuleWithoutSupplyOrStoppedIsUnknown)
{
    told("+A2DPSTAT=4");
    board_.analog.state = bt1058::AnalogState::Off;
    step();
    EXPECT_EQ(heard(), SpeakerListening::Unknown);
    board_.analog.state = bt1058::AnalogState::On;
    startWith(model_, bt1058_test::kSettleSteps);
    told("+A2DPSTAT=3");
    service_.shutDown();
    EXPECT_EQ(heard(), SpeakerListening::Unknown);
}

}  // namespace
