// uses-cert: stamp-file GOLD DAC3-6EF1-1CDF-48E6
/// @file
/// The settings of the module, and its one reboot, wait until the DSP gives
/// the audio clock.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using boot::BtStatus;
using bt1058::DspClock;
using bt1058_test::kDspLateSteps;
using bt1058_test::kManySteps;
using bt1058_test::kSettleSteps;
using bt1058_test::Memory;
using bt1058_test::ModuleModel;

constexpr std::string_view kPing = "AT\r\n";
constexpr std::string_view kReboot = "AT+REBOOT\r\n";

/// A module that needs PROFILE written and one reboot.
// uses-cert: stamp GOLD 6745-EFCD-4794-F23F
ModuleModel receiver()
{
    return ModuleModel(bt1058_test::rightSettings(), Memory::Keeps,
                       bt1058_test::v212());
}

/// Fixture: the service with a DSP that has not given its clock yet.
// uses-cert: stamp GOLD 0A7D-E0B3-8F2D-C7CE
class DspWaitTest : public bt1058_test::ServiceFixture {
protected:
    /// Whether nothing but the ping was ever written.
    // uses-cert: stamp GOLD 28A1-644C-0C3E-B640
    bool onlyPinged() const
    {
        return std::ranges::all_of(
            board_.log.written,
            [](const std::string& line) { return line == kPing; });
    }

    /// Converses until the line goes out.
    // uses-cert: stamp GOLD F6EE-A730-02C1-F270
    void converseUntil(ModuleModel& model, std::string_view line)
    {
        for (std::uint32_t done = 0; done < kSettleSteps; ++done) {
            converse(model, 1);
            if (count(line) > 0) {
                return;
            }
        }
    }
};

/// The module answers, yet no line of the settings and no reboot goes out.
// uses-cert: stamp GOLD CA7E-9C15-1274-1495
TEST_F(DspWaitTest, NoSettingGoesOutWithoutTheClockOfTheDsp)
{
    dsp_.clock = DspClock::Absent;
    ModuleModel model = receiver();
    startWith(model, kManySteps);
    EXPECT_TRUE(onlyPinged());
    EXPECT_GT(count(kPing), 0);
}

/// A DSP already running changes nothing of the reconciliation.
// uses-cert: stamp GOLD 005C-C46F-08A5-6AED
TEST_F(DspWaitTest, ARunningDspReconcilesAtOnce)
{
    ModuleModel model = receiver();
    startWith(model, kSettleSteps);
    EXPECT_EQ(count(bt1058::kAtProfileSetSource), 1);
    EXPECT_EQ(count(kReboot), 1);
    EXPECT_EQ(status(), BtStatus::Ready);
}

/// A clock that comes 20 s later starts the reconciliation then, once.
// uses-cert: stamp GOLD 935E-D6D2-1474-A88D
TEST_F(DspWaitTest, ALateDspReconcilesOnceWithOneReboot)
{
    dsp_.clock = DspClock::Absent;
    ModuleModel model = receiver();
    startWith(model, kDspLateSteps);
    ASSERT_EQ(count(kReboot), 0);
    dsp_.clock = DspClock::Running;
    converse(model, kManySteps);
    EXPECT_EQ(count(bt1058::kAtProfileSetSource), 1);
    EXPECT_EQ(count(kReboot), 1);
    EXPECT_EQ(status(), BtStatus::Ready);
}

/// The wait has its own status, not a failure of the module.
// uses-cert: stamp GOLD 53A6-214C-2503-16E3
TEST_F(DspWaitTest, TheWaitIsShownAsItsStatus)
{
    dsp_.clock = DspClock::Absent;
    ModuleModel model = receiver();
    startWith(model, kManySteps);
    EXPECT_EQ(status(), BtStatus::WaitingDsp);
    EXPECT_EQ(board_.cell.verdict(), BtStatus::WaitingDsp);
}

/// A clock lost after the reconciliation brings no second reboot.
// uses-cert: stamp GOLD 4DF8-F2AD-CE0B-847E
TEST_F(DspWaitTest, ADspLostAfterwardsBringsNoSecondReboot)
{
    ModuleModel model = receiver();
    startWith(model, kSettleSteps);
    dsp_.clock = DspClock::Absent;
    converse(model, kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    dsp_.clock = DspClock::Running;
    converse(model, kSettleSteps);
    EXPECT_EQ(count(kReboot), 1);
}

/// A clock lost between PROFILE and the reboot holds the reboot back.
// uses-cert: stamp GOLD CC60-110A-72C1-25E6
TEST_F(DspWaitTest, ADspLostMidwayHoldsTheReboot)
{
    ModuleModel model = receiver();
    reachWaiting();
    board_.log.incoming = "+VER=1\r\n";
    converseUntil(model, bt1058::kAtProfileSetSource);
    dsp_.clock = DspClock::Absent;
    converse(model, kSettleSteps);
    EXPECT_EQ(count(kReboot), 0);
    EXPECT_EQ(status(), BtStatus::WaitingDsp);
    dsp_.clock = DspClock::Running;
    converse(model, kSettleSteps);
    EXPECT_EQ(count(kReboot), 1);
    EXPECT_EQ(status(), BtStatus::Ready);
}

}  // namespace
