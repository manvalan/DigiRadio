// uses-cert: stamp-file GOLD 5E34-02FF-8676-6ABD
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

// uses-cert: stamp GOLD EB19-ED7A-2FFD-40E5
class BtForgetRunTest : public ::testing::Test {
protected:
    bt1058::BtForgetRun run_{
        bt1058::BtForgetOrder{*bt1058::parseBtMac("08F000000001")}};
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 3A94-EAB3-6659-6B85
    std::string write() { return writeLine(run_, nowMs_); }

    // uses-cert: stamp GOLD FD5E-6807-0CC2-CD7C
    void answer(BtAnswerOutcome outcome)
    {
        run_.onAnswer(outcome);
        run_.tick(at(nowMs_));
    }

    // uses-cert: stamp GOLD 772C-94A3-A7A3-C991
    void removeByMac()
    {
        ASSERT_EQ(write(), kDrop);
        say(run_, "+A2DPSTAT=1");
        answer(BtAnswerOutcome::Ok);
        ASSERT_EQ(write(), kByMac);
        answer(BtAnswerOutcome::Ok);
        ASSERT_EQ(write(), kList);
    }

    // uses-cert: stamp GOLD FC64-2A81-86B6-747B
    void listEnds(const char* held)
    {
        if (held != nullptr) {
            say(run_, held);
        }
        say(run_, "+PLIST=E");
        answer(BtAnswerOutcome::Ok);
    }

    // uses-cert: stamp GOLD 35B1-C0BD-8576-980F
    bool isDone() const
    {
        return run_.report().has_value() && run_.report()->has_value();
    }
};

// uses-cert: stamp GOLD BFA6-3C10-CCF4-BFC2
TEST_F(BtForgetRunTest, AnEmptyListReadBackConfirmsTheRemoval)
{
    removeByMac();
    listEnds(nullptr);
    EXPECT_TRUE(isDone());
}

// uses-cert: stamp GOLD 6D4A-61A3-511B-D86C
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

// uses-cert: stamp GOLD B258-0693-1A69-8264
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

// uses-cert: stamp GOLD E2E0-AAC7-D906-CDEA
TEST_F(BtForgetRunTest, TheIndexZeroIsNeverRemoved)
{
    removeByMac();
    listEnds("+PLIST=0,320,08F000000001,x");
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
    EXPECT_EQ(write(), "");
}

// uses-cert: stamp GOLD 5D09-CF29-343F-F900
TEST_F(BtForgetRunTest, AListWithoutItsEndConfirmsNothing)
{
    removeByMac();
    answer(BtAnswerOutcome::Ok);
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
}

// uses-cert: stamp GOLD 2616-1ABF-67C1-BD5C
TEST_F(BtForgetRunTest, AMuteReadingGivesNoAnswer)
{
    removeByMac();
    answer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(failureOf(run_), BtJobFailure::NoAnswer);
}

// uses-cert: stamp GOLD 4AB0-7F3C-8FFC-C5D1
TEST_F(BtForgetRunTest, WaitsForStandbyAskingTheState)
{
    ASSERT_EQ(write(), kDrop);
    answer(BtAnswerOutcome::Ok);
    ASSERT_EQ(write(), kAsk);
    run_.tick(at(kStartMs + bt1058::kBtIdleWaitMs));
    EXPECT_EQ(write(), kByMac);
}

// uses-cert: stamp GOLD BF6D-2D90-DB42-C57A
TEST_F(BtForgetRunTest, StopAborts)
{
    ASSERT_EQ(write(), kDrop);
    run_.stop();
    EXPECT_EQ(failureOf(run_), BtJobFailure::Aborted);
    EXPECT_EQ(write(), "");
}

}  // namespace
