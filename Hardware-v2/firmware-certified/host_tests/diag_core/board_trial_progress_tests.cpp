// uses-cert: stamp-file GOLD 583F-C8CF-43F6-24FA
/// @file
/// Host tests of the trial progress the version route reads.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "diag_api/board_trial_progress.hpp"
#include "diag_fakes.hpp"
#include "fake_boot_state_query.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"

namespace {

/// The names of the pending checks of a view.
// uses-cert: stamp GOLD ADE5-8069-613A-C80A
std::vector<std::string> namesOf(const api::TrialProgressView& view)
{
    std::vector<std::string> names;
    for (const api::CheckName& check : view.pending) {
        names.push_back(check.text());
    }
    return names;
}

}  // namespace

/// Fixture with the cells the confirm task publishes to.
// uses-cert: stamp GOLD 65BC-B0D6-8571-59F5
class BoardTrialProgressTest : public ::testing::Test {
protected:
    /// What the port answers now.
    // uses-cert: stamp GOLD AAC2-5A8D-B511-5501
    [[nodiscard]] api::TrialProgressView view() const
    {
        const auto answer = adapter_.progress();
        EXPECT_TRUE(answer.has_value());
        return answer.value_or(
            api::TrialProgressView{core::Delay<core::s>{0},
                                   core::Delay<core::s>{0}, {},
                                   boot::TrialWaiting::None});
    }

    diag_test::FakeClock clock_;
    fakes::FakeBootStateQuery image_;
    boot::AnalogOnWindow window_;
    boot::ConfirmProgress progress_{image_};
    diag::BoardTrialProgress adapter_{window_, progress_, clock_};
};

/// At the start every check is named as the diag routes name it.
// uses-cert: stamp GOLD 59D3-2500-0D5B-27CB
TEST_F(BoardTrialProgressTest, AtTheStartEveryCheckIsNamed)
{
    const std::vector<std::string> expected{
        "nvs",         "wifi",      "http_loopback", "task_heartbeat",
        "guard_write", "safe_slot", "peripherals"};
    EXPECT_EQ(view().audio.value(), 0);
    EXPECT_EQ(namesOf(view()), expected);
}

/// The seconds are those matured at the instant of the clock.
// uses-cert: stamp GOLD B033-7A57-886D-7026
TEST_F(BoardTrialProgressTest, TheSecondsAreThoseMaturedNow)
{
    window_.observe({boot::AnalogState::On, core::PowerEpoch::first()},
                    clock_.now());
    clock_.uptime = boot_test::kHalfHourMs.value();
    EXPECT_EQ(view().audio, boot_test::kHalfHour);
}

/// Only the checks not passed are named.
// uses-cert: stamp GOLD 3349-271A-770D-17B9
TEST_F(BoardTrialProgressTest, APassedCheckIsNotNamed)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    progress_.publishChecks(report);
    EXPECT_EQ(namesOf(view()), std::vector<std::string>{"wifi"});
}

/// A confirmed image has a whole window and nothing pending.
// uses-cert: stamp GOLD 39CE-99E6-A4D1-5A14
TEST_F(BoardTrialProgressTest, AConfirmedImageHasNothingPending)
{
    image_.setState(boot::BootImageState::Valid);
    EXPECT_EQ(view().audio, boot::kConfirmAnalogWindow);
    EXPECT_TRUE(view().pending.empty());
}
