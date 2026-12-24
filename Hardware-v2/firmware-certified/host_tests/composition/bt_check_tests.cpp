// uses-cert: stamp-file GOLD 7C4E-397A-4332-D86F
/// @file
/// Tests of the diag check of the Bluetooth module.
#include <gtest/gtest.h>

#include <array>
#include <string_view>
#include <utility>

#include "bt_check_test_constants.hpp"
#include "composition/bt_check.hpp"

namespace {

using boot::BtStatus;
using diag::Outcome;

/// A clock the test sets.
// uses-cert: stamp GOLD 95F1-28E3-CA9A-729F
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD B16B-F2FB-5902-7727
    core::Instant<core::ms> now() const override { return at; }

    core::Instant<core::ms> at{core::Delay<core::ms>{1}};
};

// uses-cert: stamp GOLD 5294-C806-FB13-B76E
class BtCheckTest : public ::testing::Test {
protected:
    boot::BtStatusCell cell_;
    SetClock clock_;
    composition::BtCheck check_{cell_, clock_};

    /// Publishes the rate the module told of its I2S input.
    // uses-cert: stamp GOLD D4B1-9648-998B-C015
    void tellI2sRate(std::uint32_t rate)
    {
        cell_.reportStream({{boot::SampleRate{rate}, {}, {}}, {}});
    }

    // uses-cert: stamp GOLD 33D2-4573-4863-4B71
    void expect(BtStatus status, Outcome outcome,
                std::string_view detail) const
    {
        const diag::Reading reading = check_.read();
        EXPECT_EQ(reading.outcome, outcome) << detail;
        EXPECT_EQ(std::string_view(reading.detail.data()), detail);
        EXPECT_EQ(reading.takenAtMs, 1) << static_cast<int>(status);
    }
};

/// Each status published on a fresh cell has its outcome and reason.
// uses-cert: stamp GOLD 4DB0-4C54-055D-140C
TEST_F(BtCheckTest, EachStatusHasItsOutcome)
{
    const auto table =
        std::to_array<std::pair<BtStatus, std::pair<Outcome, const char*>>>(
            {{BtStatus::NotStarted, {Outcome::NotRun, "not_started"}},
             {BtStatus::Resetting, {Outcome::NotRun, "resetting"}},
             {BtStatus::WaitingDsp, {Outcome::NotRun, "waiting_dsp"}},
             {BtStatus::Configuring, {Outcome::NotRun, "configuring"}},
             {BtStatus::Ready, {Outcome::Passed, "ok"}},
             {BtStatus::NoAnswer, {Outcome::Failed, "no_answer"}},
             {BtStatus::SettingsRefused,
              {Outcome::Failed, "settings_refused"}},
             {BtStatus::SettingsNotPersisted,
              {Outcome::Failed, "settings_not_persisted"}},
             {BtStatus::RoleUnsupported,
              {Outcome::Failed, "role_unsupported"}},
             {BtStatus::AnalogOff, {Outcome::NotRun, "analog_off"}}});
    for (const auto& [status, expected] : table) {
        cell_.set(status);
        expect(status, expected.first, expected.second);
    }
}

/// A mute module stays Failed while it is tried again, until it is ready.
// uses-cert: stamp GOLD 3821-71FE-5EB9-1FCC
TEST_F(BtCheckTest, AFailureStaysDuringTheRetries)
{
    cell_.set(BtStatus::NoAnswer);
    for (const BtStatus retry : {BtStatus::Resetting, BtStatus::WaitingModule,
                                 BtStatus::Configuring}) {
        cell_.set(retry);
        expect(retry, Outcome::Failed, "no_answer");
    }
    cell_.set(BtStatus::Ready);
    expect(BtStatus::Ready, Outcome::Passed, "ok");
    cell_.set(BtStatus::Configuring);
    expect(BtStatus::Configuring, Outcome::NotRun, "configuring");
}

/// Cutting the supply forgets the failure.
// uses-cert: stamp GOLD ADD1-1D03-1F99-F310
TEST_F(BtCheckTest, ACutSupplyForgetsTheFailure)
{
    cell_.set(BtStatus::NoAnswer);
    cell_.set(BtStatus::AnalogOff);
    cell_.set(BtStatus::Resetting);
    expect(BtStatus::Resetting, Outcome::NotRun, "resetting");
}

/// A reconciled module whose I2S input is not at the rate of the DSP fails.
// uses-cert: stamp GOLD 0A95-64A8-4801-CE4A
TEST_F(BtCheckTest, AnI2sRateOtherThanTheDspOneFails)
{
    cell_.set(BtStatus::Ready);
    tellI2sRate(composition_test::kWrongI2sRate);
    expect(BtStatus::Ready, Outcome::Failed, "i2s_rate_mismatch");
}

/// Before the module is reconciled the rate is not judged.
// uses-cert: stamp GOLD 05C1-0A78-8E32-3646
TEST_F(BtCheckTest, TheI2sRateIsNotJudgedBeforeTheReconciliation)
{
    tellI2sRate(composition_test::kWrongI2sRate);
    const auto table = std::to_array<std::pair<BtStatus, const char*>>(
        {{BtStatus::NotStarted, "not_started"},
         {BtStatus::Resetting, "resetting"},
         {BtStatus::WaitingModule, "waiting"},
         {BtStatus::WaitingDsp, "waiting_dsp"},
         {BtStatus::Configuring, "configuring"}});
    for (const auto& [status, reason] : table) {
        cell_.set(status);
        expect(status, Outcome::NotRun, reason);
    }
}

/// The rate of the DSP passes.
// uses-cert: stamp GOLD AAA5-4658-54C7-793B
TEST_F(BtCheckTest, TheI2sRateOfTheDspPasses)
{
    cell_.set(BtStatus::Ready);
    tellI2sRate(composition_test::kDspI2sRate);
    expect(BtStatus::Ready, Outcome::Passed, "ok");
}

/// A failure of the module keeps its own reason.
// uses-cert: stamp GOLD 6899-937F-FC81-941F
TEST_F(BtCheckTest, AFailureOfTheModuleComesBeforeTheRate)
{
    cell_.set(BtStatus::NoAnswer);
    tellI2sRate(composition_test::kWrongI2sRate);
    expect(BtStatus::NoAnswer, Outcome::Failed, "no_answer");
}

}  // namespace
