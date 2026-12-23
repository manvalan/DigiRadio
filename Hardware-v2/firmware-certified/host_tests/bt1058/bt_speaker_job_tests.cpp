// uses-cert: stamp-file GOLD D2DD-E5A2-BB6E-C298
/// @file
/// Tests of the order the session carries out, and of its place in the
/// session.
#include <gtest/gtest.h>

#include <string>

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_session_rig.hpp"

namespace {

using bt1058::BtJobFailure;
using bt1058_test::at;
using bt1058_test::ModuleModel;
using bt1058_test::kPairOff;
using bt1058_test::kPing;
using bt1058_test::kPoll;
using bt1058_test::SessionFixture;

constexpr std::string_view kDrop = "AT+A2DPDISC\r\n";
constexpr std::string_view kAudio = "AT+A2DPAUDIO=1\r\n";
constexpr std::string_view kScan = "AT+SCAN=1\r\n";

// uses-cert: stamp GOLD 2188-1D31-A597-CC17
class BtSpeakerJobTest : public SessionFixture {
protected:
    bt1058::BtConnectOrder connect_{
        *bt1058::parseBtMac("000C8A000001"),
        core::Delay<core::ms>{bt1058_test::kConnectBudgetMs}};

    // uses-cert: stamp GOLD EFC5-F6B5-4468-346B
    void run(std::uint32_t steps)
    {
        ModuleModel model;
        converse(model, steps);
    }

    // uses-cert: stamp GOLD 0EF4-AEA1-C9A0-DC34
    std::optional<BtJobFailure> failure()
    {
        const auto& report = session_.job().report();
        if (!report || report->has_value()) {
            return std::nullopt;
        }
        return report->error();
    }

    // uses-cert: stamp GOLD A7B4-7AD6-B684-0E17
    void settleAndStart(const bt1058::BtOrder& order)
    {
        settle();
        session_.job().start(order);
        written_.clear();
    }
};

// uses-cert: stamp GOLD 1273-A9AA-CEBB-FCD1
TEST_F(BtSpeakerJobTest, NoPingNorQueryWhileAnOrderRuns)
{
    settleAndStart(connect_);
    ModuleModel model;
    say("+A2DPSTAT=2");
    run(bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kDrop), 1);
    EXPECT_EQ(count(kPing), 0);
    EXPECT_EQ(count("AT+A2DPCONN=000C8A000001\r\n"), 1);
    EXPECT_EQ(count(kPairOff), 0);
}

// uses-cert: stamp GOLD 8279-0A39-807A-5EC4
TEST_F(BtSpeakerJobTest, TheQueriesComeBackAfterTheOrder)
{
    settleAndStart(bt1058::BtDisconnectOrder{});
    run(bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kDrop), 1);
    EXPECT_FALSE(session_.job().isExclusive());
    ASSERT_TRUE(session_.job().report().has_value());
    EXPECT_GT(count(kPoll), 0);
}

// uses-cert: stamp GOLD B3D8-44F1-E3A4-EFE8
TEST_F(BtSpeakerJobTest, TheSupplyOffEndsTheOrderAsAnalogOff)
{
    settleAndStart(connect_);
    tickAt(nowMs_ + bt1058_test::kStepMs, bt1058::BtPhase::Off);
    EXPECT_EQ(failure(), BtJobFailure::AnalogOff);
}

// uses-cert: stamp GOLD D2EE-5D4B-645C-0F90
TEST_F(BtSpeakerJobTest, AnOrderBeforeTheModuleIsReadyIsRefused)
{
    session_.job().start(connect_);
    tickAt(nowMs_, bt1058::BtPhase::WaitingModule);
    EXPECT_EQ(failure(), BtJobFailure::NotReady);
}

// uses-cert: stamp GOLD 5F91-D340-EDCF-AD72
TEST_F(BtSpeakerJobTest, ARestartedModuleAbortsTheOrder)
{
    settleAndStart(connect_);
    say("+VER=FSC-BT1058,V2.1.2,20260923");
    EXPECT_EQ(failure(), BtJobFailure::Aborted);
}

// uses-cert: stamp GOLD AC8A-8934-7F73-98B6
TEST_F(BtSpeakerJobTest, AMuteModuleEndsTheOrderAsNoAnswer)
{
    settleAndStart(connect_);
    for (std::uint32_t line = 0; line < bt1058::kBtJobSilences; ++line) {
        ASSERT_FALSE(write().empty());
        tickAt(nowMs_ + bt1058::kBtConnectAnswerMs);
    }
    EXPECT_EQ(failure(), BtJobFailure::NoAnswer);
}

// uses-cert: stamp GOLD F6AC-2A00-B597-1B0E
TEST_F(BtSpeakerJobTest, ASearchWritesItsLineThroughTheSession)
{
    settleAndStart(bt1058::BtScanOrder{
        core::Delay<core::s>{bt1058_test::kInquiryS}});
    run(bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kScan), 1);
    EXPECT_EQ(count("AT+SCAN=0\r\n"), 1);
    ASSERT_TRUE(session_.job().report().has_value());
}

// uses-cert: stamp GOLD A861-F6F7-CE72-ADC1
TEST_F(BtSpeakerJobTest, ConnectedWithoutAudioItIsAskedFiveTimes)
{
    settle();
    written_.clear();
    say("+A2DPSTAT=3");
    for (std::uint32_t step = 0; step < bt1058_test::kManySteps; ++step) {
        tickAt(nowMs_ + bt1058_test::kStepMs);
        const std::string line = write();
        if (!line.empty()) {
            say(line == kAudio ? "ERROR" : "OK");
        }
    }
    EXPECT_EQ(count(kAudio), bt1058::kBtAudioKicks);
}

}  // namespace
