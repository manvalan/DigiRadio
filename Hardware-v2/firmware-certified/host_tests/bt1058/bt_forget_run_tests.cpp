// uses-cert: stamp-file GOLD 5674-61DA-CE11-35CD
/// @file
/// Tests of the removal of a pairing. The list lines are the ones measured
/// on board 3 (V2.1.2), with invented addresses.
#include <gtest/gtest.h>

#include <string>

#include "bt1058/bt_forget_run.hpp"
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

constexpr char kDrop[] = "AT+DSCA\r\n";
constexpr char kAsk[] = "AT+A2DPSTAT\r\n";
constexpr char kByMac[] = "AT+PLIST=08F000000001\r\n";
constexpr char kByIndex[] = "AT+PLIST=1\r\n";
constexpr char kList[] = "AT+PLIST\r\n";
constexpr char kHeld[] =
    "+PLIST=1,320,08F000000001,EDIFIER R1280DBs";

// uses-cert: stamp GOLD 4F7C-D9C2-17F1-8D39
class BtForgetRunTest : public ::testing::Test {
protected:
    bt1058::BtForgetRun run_{
        bt1058::BtForgetOrder{*bt1058::parseBtMac("08F000000001")}};
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 59FF-95F4-D32E-2700
    std::string write() { return writeLine(run_, nowMs_); }

    // uses-cert: stamp GOLD 6BDA-C37E-2C0B-AD52
    void answer(BtAnswerOutcome outcome)
    {
        run_.onAnswer(outcome);
        run_.tick(at(nowMs_));
    }

    // uses-cert: stamp GOLD 87B3-8C1B-1EDD-3505
    void removeByMac()
    {
        ASSERT_EQ(write(), kDrop);
        say(run_, "+A2DPSTAT=1");
        answer(BtAnswerOutcome::Ok);
        ASSERT_EQ(write(), kByMac);
        answer(BtAnswerOutcome::Ok);
        ASSERT_EQ(write(), kList);
    }

    // uses-cert: stamp GOLD 32D8-17C0-95DD-5D81
    void listEnds(const char* held)
    {
        if (held != nullptr) {
            say(run_, held);
        }
        say(run_, "+PLIST=E");
        answer(BtAnswerOutcome::Ok);
    }

    // uses-cert: stamp GOLD 893E-1822-330F-6D4E
    bool isDone() const
    {
        return run_.report().has_value() && run_.report()->has_value();
    }
};

// uses-cert: stamp GOLD 525E-924F-7F02-5B1A
TEST_F(BtForgetRunTest, AnEmptyListReadBackConfirmsTheRemoval)
{
    removeByMac();
    listEnds(nullptr);
    EXPECT_TRUE(isDone());
}

// uses-cert: stamp GOLD B7D9-D8EF-42B9-337C
TEST_F(BtForgetRunTest, OkWithoutRemovalIsFollowedByTheRemovalByIndex)
{
    removeByMac();
    listEnds(kHeld);
    EXPECT_FALSE(run_.report().has_value());
    ASSERT_EQ(write(), kByIndex);
    answer(BtAnswerOutcome::Ok);
    ASSERT_EQ(write(), kList);
    listEnds(nullptr);
    EXPECT_TRUE(isDone());
}

// uses-cert: stamp GOLD E287-6F04-CF60-ADDD
TEST_F(BtForgetRunTest, StillThereAfterTheIndexIsNotRemoved)
{
    removeByMac();
    listEnds(kHeld);
    ASSERT_EQ(write(), kByIndex);
    answer(BtAnswerOutcome::Ok);
    ASSERT_EQ(write(), kList);
    listEnds(kHeld);
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
    EXPECT_EQ(write(), "");
}

// uses-cert: stamp GOLD DBE2-378B-D71A-ADC8
TEST_F(BtForgetRunTest, TheIndexZeroIsNeverRemoved)
{
    removeByMac();
    listEnds("+PLIST=0,320,08F000000001,x");
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
    EXPECT_EQ(write(), "");
}

// uses-cert: stamp GOLD A068-FB39-CE15-056E
TEST_F(BtForgetRunTest, AListWithoutItsEndConfirmsNothing)
{
    removeByMac();
    answer(BtAnswerOutcome::Ok);
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
}

// uses-cert: stamp GOLD 368D-0B0D-AF88-4AA2
TEST_F(BtForgetRunTest, AMuteReadingGivesNoAnswer)
{
    removeByMac();
    answer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(failureOf(run_), BtJobFailure::NoAnswer);
}

// uses-cert: stamp GOLD 5E68-5307-7D4E-C85C
TEST_F(BtForgetRunTest, WaitsForStandbyAskingTheState)
{
    ASSERT_EQ(write(), kDrop);
    answer(BtAnswerOutcome::Ok);
    ASSERT_EQ(write(), kAsk);
    run_.tick(at(kStartMs + bt1058::kBtIdleWaitMs));
    EXPECT_EQ(write(), kByMac);
}

// uses-cert: stamp GOLD 164C-99D6-E200-D49F
TEST_F(BtForgetRunTest, StopAborts)
{
    ASSERT_EQ(write(), kDrop);
    run_.stop();
    EXPECT_EQ(failureOf(run_), BtJobFailure::Aborted);
    EXPECT_EQ(write(), "");
}

}  // namespace
