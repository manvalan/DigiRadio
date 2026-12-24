// uses-cert: stamp-file GOLD 763F-524F-820A-5E42
/// @file
/// Tests of one connection and of its end. The lines are the ones measured
/// on board 3 with an EDIFIER speaker, with invented addresses.
#include <gtest/gtest.h>

#include <initializer_list>
#include <string>

#include "bt1058/bt_connect_run.hpp"
#include "bt1058/bt_disconnect_run.hpp"
#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_run_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::BtAnswerOutcome;
using bt1058::BtJobFailure;
using bt1058_test::at;
using bt1058_test::failureOf;
using bt1058_test::kStartMs;
using bt1058_test::say;
using bt1058_test::writeLine;

constexpr char kDrop[] = "AT+A2DPDISC\r\n";
constexpr char kAsk[] = "AT+A2DPSTAT\r\n";
constexpr char kConnect[] = "AT+A2DPCONN=000C8A000001\r\n";
constexpr char kAudio[] = "AT+A2DPAUDIO=1\r\n";

/// The connection of an address no search ever told.
// uses-cert: stamp GOLD 9944-C177-5DD6-92A5
class BtConnectRunTest : public ::testing::Test {
protected:
    bt1058::BtConnectRun run_{bt1058::BtConnectOrder{
        *bt1058::parseBtMac("000C8A000001"),
        core::Delay<core::ms>{bt1058_test::kConnectBudgetMs}}};
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 1C5C-EAB2-0864-2608
    void hear(std::initializer_list<const char*> lines)
    {
        for (const char* line : lines) {
            say(run_, line);
        }
        run_.tick(at(nowMs_));
    }

    // uses-cert: stamp GOLD CAA8-C721-E029-D0C1
    void answer(BtAnswerOutcome outcome)
    {
        run_.onAnswer(outcome);
        run_.tick(at(nowMs_));
    }

    // uses-cert: stamp GOLD FDBA-741E-8566-AE57
    std::string write() { return writeLine(run_, nowMs_); }

    // uses-cert: stamp GOLD EDE3-7A5A-4BB9-1021
    void passTime(std::uint32_t ms)
    {
        nowMs_ += ms;
        run_.tick(at(nowMs_));
    }

    /// Up to the OK of the connection, the module connecting.
    // uses-cert: stamp GOLD 7D93-2E90-D514-EF25
    void reachConnecting()
    {
        ASSERT_EQ(write(), kDrop);
        answer(BtAnswerOutcome::Ok);
        ASSERT_EQ(write(), kAsk);
        hear({"+A2DPSTAT=1"});
        ASSERT_EQ(write(), kConnect);
        hear({"+A2DPSTAT=2", "+AVRCPSTAT=2"});
        answer(BtAnswerOutcome::Ok);
    }

    // uses-cert: stamp GOLD 319A-968B-EF8B-06A3
    void reachLinked()
    {
        reachConnecting();
        hear({"+PAIRREQ=957407,000C8A000001", "+PAIRED=000C8A000001",
              "+A2DPSTAT=3", "+DEVSTAT=5"});
    }
};

// uses-cert: stamp GOLD 2FAB-4477-0E90-2CAF
TEST_F(BtConnectRunTest, TheMeasuredConnectionSucceedsDespiteTheAudioError)
{
    reachLinked();
    ASSERT_EQ(write(), kAudio);
    hear({"+ABSVOL=127"});
    answer(BtAnswerOutcome::Error);
    hear({"+A2DPSTAT=4", "+A2DPSR=48000"});
    EXPECT_FALSE(run_.report().has_value());
    hear({"+A2DPENC=1", "+A2DPSTAT=5"});
    ASSERT_TRUE(run_.report().has_value());
    EXPECT_TRUE(run_.report()->has_value());
}

// uses-cert: stamp GOLD 8608-6A3E-BF5B-9FDA
TEST_F(BtConnectRunTest, ConnectedWithoutAudioIsStillConnected)
{
    reachLinked();
    ASSERT_EQ(write(), kAudio);
    answer(BtAnswerOutcome::Error);
    passTime(bt1058::kBtStreamWaitMs);
    ASSERT_TRUE(run_.report().has_value());
    EXPECT_TRUE(run_.report()->has_value());
}

// uses-cert: stamp GOLD 1C5A-EDCB-1145-E52A
TEST_F(BtConnectRunTest, ErrorToTheConnectionRefuses)
{
    ASSERT_EQ(write(), kDrop);
    answer(BtAnswerOutcome::Error);
    ASSERT_EQ(write(), kAsk);
    hear({"+A2DPSTAT=1"});
    ASSERT_EQ(write(), kConnect);
    answer(BtAnswerOutcome::Error);
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
}

// uses-cert: stamp GOLD A373-5964-7FBF-C619
TEST_F(BtConnectRunTest, BackInStandbyAfterConnectingRefuses)
{
    reachConnecting();
    hear({"+A2DPSTAT=1"});
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
}

// uses-cert: stamp GOLD 5238-4D9D-CB04-E6A2
TEST_F(BtConnectRunTest, AnOldConnectedStateDoesNotCount)
{
    ASSERT_EQ(write(), kDrop);
    hear({"+A2DPSTAT=3"});
    answer(BtAnswerOutcome::Ok);
    passTime(bt1058::kBtIdleWaitMs);
    ASSERT_EQ(write(), kConnect);
    answer(BtAnswerOutcome::Ok);
    EXPECT_EQ(write(), kAsk);
    EXPECT_FALSE(run_.report().has_value());
}

// uses-cert: stamp GOLD F196-4313-00ED-AE25
TEST_F(BtConnectRunTest, TheStateIsAskedOncePerPeriod)
{
    reachConnecting();
    EXPECT_EQ(write(), kAsk);
    EXPECT_EQ(write(), "");
    passTime(bt1058::kBtProbePeriodMs);
    EXPECT_EQ(write(), kAsk);
}

// uses-cert: stamp GOLD 060D-F006-2855-4A50
TEST_F(BtConnectRunTest, TheBudgetEndsASpeakerThatNeverAnswers)
{
    reachConnecting();
    passTime(bt1058_test::kConnectBudgetMs);
    EXPECT_EQ(failureOf(run_), BtJobFailure::TimedOut);
}

// uses-cert: stamp GOLD 3281-61BE-1787-DA5D
TEST_F(BtConnectRunTest, StopAborts)
{
    reachConnecting();
    run_.stop();
    EXPECT_EQ(failureOf(run_), BtJobFailure::Aborted);
    EXPECT_EQ(write(), "");
}

// uses-cert: stamp GOLD 92BF-568B-3A2D-A2CF
TEST(BtDisconnectRunTest, DropsOnceAndSucceeds)
{
    bt1058::BtDisconnectRun run;
    ASSERT_EQ(writeLine(run, kStartMs), kDrop);
    EXPECT_EQ(writeLine(run, kStartMs), "");
    run.onAnswer(BtAnswerOutcome::Error);
    ASSERT_TRUE(run.report().has_value());
    EXPECT_TRUE(run.report()->has_value());
}

// uses-cert: stamp GOLD BC3B-E89D-53C8-EFDB
TEST(BtDisconnectRunTest, AMuteModuleGivesNoAnswer)
{
    bt1058::BtDisconnectRun run;
    ASSERT_EQ(writeLine(run, kStartMs), kDrop);
    run.onAnswer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(failureOf(run), BtJobFailure::NoAnswer);
}

}  // namespace
