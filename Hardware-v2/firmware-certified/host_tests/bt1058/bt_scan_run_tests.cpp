// uses-cert: stamp-file GOLD 6EAC-144C-855E-8D14
/// @file
/// Tests of one search of speakers. The lines are the ones measured on board
/// 3 (V2.1.0 and V2.1.2), with invented addresses.
#include <gtest/gtest.h>

#include <string>

#include "bt1058/bt_scan_run.hpp"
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

constexpr char kStart[] = "AT+SCAN=1\r\n";
constexpr char kStop[] = "AT+SCAN=0\r\n";
constexpr char kEdifier[] =
    "+SCAN=1,2,08F000000001,-57,16,EDIFIER R1280DBs";
constexpr char kMacBook[] =
    "+SCAN=2,2,A09A00000002,-52,26,MacBook Air di Michele (2)";

// uses-cert: stamp GOLD 847D-5174-B843-E0AF
class BtScanRunTest : public ::testing::Test {
protected:
    bt1058::BtScanRun run_{bt1058::BtScanOrder{
        core::Delay<core::s>{bt1058_test::kInquiryS}}};

    // uses-cert: stamp GOLD 223E-7508-CF92-6253
    void start()
    {
        ASSERT_EQ(writeLine(run_, kStartMs), kStart);
    }

    // uses-cert: stamp GOLD EB20-01D4-AB57-856D
    void finishStop()
    {
        ASSERT_EQ(writeLine(run_, kStartMs), kStop);
        run_.onAnswer(BtAnswerOutcome::Ok);
    }
};

// uses-cert: stamp GOLD 4F9D-B912-A47B-DFEC
TEST_F(BtScanRunTest, TheMeasuredSearchEndsAtItsMarker)
{
    start();
    say(run_, "+DEVSTAT=15");
    run_.onAnswer(BtAnswerOutcome::Ok);
    say(run_, kEdifier);
    say(run_, kMacBook);
    say(run_, "+SCAN=E");
    say(run_, "+DEVSTAT=7");
    finishStop();
    const auto report = run_.report();
    ASSERT_TRUE(report && report->has_value());
    ASSERT_EQ((*report)->size(), 2U);
    EXPECT_EQ(bt1058::btMacText((**report)[1].mac), "A09A00000002");
}

// uses-cert: stamp GOLD CB37-2F33-E348-AC30
TEST_F(BtScanRunTest, TheTimeEndsTheListeningWithoutAMarker)
{
    start();
    say(run_, kEdifier);
    run_.onAnswer(BtAnswerOutcome::Ok);
    run_.tick(at(kStartMs + bt1058_test::kInquiryEndMs - 1));
    EXPECT_EQ(writeLine(run_, kStartMs), "");
    run_.tick(at(kStartMs + bt1058_test::kInquiryEndMs));
    finishStop();
    ASSERT_TRUE(run_.report().has_value());
    EXPECT_EQ((*run_.report())->size(), 1U);
}

// uses-cert: stamp GOLD E7A4-7FD1-251C-A3D4
TEST_F(BtScanRunTest, OneEntryPerAddressAndTheStrangeLinesAreCounted)
{
    start();
    run_.onAnswer(BtAnswerOutcome::Ok);
    say(run_, kEdifier);
    say(run_, kEdifier);
    say(run_, "+SCAN=what");
    say(run_, "+SCAN=E");
    finishStop();
    ASSERT_TRUE(run_.report().has_value());
    EXPECT_EQ((*run_.report())->size(), 1U);
    EXPECT_EQ(run_.discarded(), 1U);
}

// uses-cert: stamp GOLD 4FC9-D39B-2A65-4AD1
TEST_F(BtScanRunTest, TheListIsBounded)
{
    start();
    for (std::size_t index = 0; index <= bt1058::kBtScanListMax; ++index) {
        const std::string digit(1, bt1058::kHexDigits[index %
                                                      bt1058::kHexBase]);
        const std::string tens(1, bt1058::kHexDigits[index /
                                                     bt1058::kHexBase]);
        say(run_, "+SCAN=1,2,0000000000" + tens + digit + ",-57,1,a");
    }
    say(run_, "+SCAN=E");
    finishStop();
    ASSERT_TRUE(run_.report().has_value());
    EXPECT_EQ((*run_.report())->size(), bt1058::kBtScanListMax);
}

// uses-cert: stamp GOLD 55C8-2759-64AE-6029
TEST_F(BtScanRunTest, ErrorRefusesTheSearch)
{
    start();
    run_.onAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(failureOf(run_), BtJobFailure::Refused);
}

// uses-cert: stamp GOLD 656C-730F-C8D8-73DA
TEST_F(BtScanRunTest, AMuteModuleGivesNoAnswer)
{
    start();
    run_.onAnswer(BtAnswerOutcome::TimedOut);
    run_.tick(at(kStartMs + bt1058_test::kInquiryEndMs));
    ASSERT_EQ(writeLine(run_, kStartMs), kStop);
    run_.onAnswer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(failureOf(run_), BtJobFailure::NoAnswer);
}

// uses-cert: stamp GOLD 8211-A940-6848-5D1E
TEST_F(BtScanRunTest, StoppingSendsTheStopAndAborts)
{
    start();
    run_.onAnswer(BtAnswerOutcome::Ok);
    run_.stop();
    finishStop();
    EXPECT_EQ(failureOf(run_), BtJobFailure::Aborted);
}

// uses-cert: stamp GOLD 14BD-9CFB-F4F0-CF6F
TEST_F(BtScanRunTest, StoppingBeforeTheStartSendsNothing)
{
    run_.stop();
    EXPECT_EQ(writeLine(run_, kStartMs), "");
    EXPECT_EQ(failureOf(run_), BtJobFailure::Aborted);
}

}  // namespace
