// uses-cert: stamp-file GOLD 9E55-B249-EFA8-7F88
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
// uses-cert: stamp GOLD DD5E-A8B4-70EE-215E
ModuleModel receiver()
{
    return ModuleModel(bt1058_test::rightSettings(), Memory::Keeps,
                       bt1058_test::v212());
}

/// Fixture: the service with a DSP that has not given its clock yet.
// uses-cert: stamp GOLD 8F89-97E3-99DF-12B2
class DspWaitTest : public bt1058_test::ServiceFixture {
protected:
    /// Whether nothing but the ping was ever written.
    // uses-cert: stamp GOLD 55EA-6F48-6117-1F24
    bool onlyPinged() const
    {
        return std::ranges::all_of(
            board_.log.written,
            [](const std::string& line) { return line == kPing; });
    }

    /// Converses until the line goes out.
    // uses-cert: stamp GOLD 95EA-4731-A481-A0B8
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
// uses-cert: stamp GOLD EA9A-EE4B-5D26-821E
TEST_F(DspWaitTest, NoSettingGoesOutWithoutTheClockOfTheDsp)
{
    dsp_.clock = DspClock::Absent;
    ModuleModel model = receiver();
    startWith(model, kManySteps);
    EXPECT_TRUE(onlyPinged());
    EXPECT_GT(count(kPing), 0);
}

/// A DSP already running changes nothing of the reconciliation.
// uses-cert: stamp GOLD E011-B6DE-6934-844D
TEST_F(DspWaitTest, ARunningDspReconcilesAtOnce)
{
    ModuleModel model = receiver();
    startWith(model, kSettleSteps);
    EXPECT_EQ(count(bt1058::kAtProfileSetSource), 1);
    EXPECT_EQ(count(kReboot), 1);
    EXPECT_EQ(status(), BtStatus::Ready);
}

/// A clock that comes 20 s later starts the reconciliation then, once.
// uses-cert: stamp GOLD 3DD2-2B34-29C0-5CC6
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
// uses-cert: stamp GOLD CF59-504A-1B8D-7E28
TEST_F(DspWaitTest, TheWaitIsShownAsItsStatus)
{
    dsp_.clock = DspClock::Absent;
    ModuleModel model = receiver();
    startWith(model, kManySteps);
    EXPECT_EQ(status(), BtStatus::WaitingDsp);
    EXPECT_EQ(board_.cell.verdict(), BtStatus::WaitingDsp);
}

/// A clock lost after the reconciliation brings no second reboot.
// uses-cert: stamp GOLD D7F1-2FFE-5A53-7B78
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
// uses-cert: stamp GOLD F84F-5C2D-F6CB-7D36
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
