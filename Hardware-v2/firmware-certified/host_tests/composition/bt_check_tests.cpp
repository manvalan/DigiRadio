// uses-cert: stamp-file GOLD 6A26-BA4A-45DD-7CAC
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
// uses-cert: stamp GOLD FE5F-A9A2-40D0-9651
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD EDF7-BACB-1A24-2E35
    core::Instant<core::ms> now() const override { return at; }

    core::Instant<core::ms> at{core::Delay<core::ms>{1}};
};

// uses-cert: stamp GOLD FBFE-C86C-3853-1E66
class BtCheckTest : public ::testing::Test {
protected:
    boot::BtStatusCell cell_;
    SetClock clock_;
    composition::BtCheck check_{cell_, clock_};

    /// Publishes the rate the module told of its I2S input.
    // uses-cert: stamp GOLD 4CE0-330E-F3AD-0B5F
    void tellI2sRate(std::uint32_t rate)
    {
        cell_.reportStream({{boot::SampleRate{rate}, {}, {}}, {}});
    }

    // uses-cert: stamp GOLD 0905-93B3-94D8-8C03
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
// uses-cert: stamp GOLD DFE3-298F-D578-F772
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
// uses-cert: stamp GOLD 9D4E-E645-7AE3-5E9A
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
// uses-cert: stamp GOLD 65A8-19DE-2FA5-7A27
TEST_F(BtCheckTest, ACutSupplyForgetsTheFailure)
{
    cell_.set(BtStatus::NoAnswer);
    cell_.set(BtStatus::AnalogOff);
    cell_.set(BtStatus::Resetting);
    expect(BtStatus::Resetting, Outcome::NotRun, "resetting");
}

/// A reconciled module whose I2S input is not at the rate of the DSP fails.
// uses-cert: stamp GOLD 698D-6488-C0FD-D5C5
TEST_F(BtCheckTest, AnI2sRateOtherThanTheDspOneFails)
{
    cell_.set(BtStatus::Ready);
    tellI2sRate(composition_test::kWrongI2sRate);
    expect(BtStatus::Ready, Outcome::Failed, "i2s_rate_mismatch");
}

/// Before the module is reconciled the rate is not judged.
// uses-cert: stamp GOLD 673A-2AB0-B219-3AC2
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
// uses-cert: stamp GOLD AF52-6AA1-DE42-86BD
TEST_F(BtCheckTest, TheI2sRateOfTheDspPasses)
{
    cell_.set(BtStatus::Ready);
    tellI2sRate(composition_test::kDspI2sRate);
    expect(BtStatus::Ready, Outcome::Passed, "ok");
}

/// A failure of the module keeps its own reason.
// uses-cert: stamp GOLD 67C7-0B32-E457-00F9
TEST_F(BtCheckTest, AFailureOfTheModuleComesBeforeTheRate)
{
    cell_.set(BtStatus::NoAnswer);
    tellI2sRate(composition_test::kWrongI2sRate);
    expect(BtStatus::NoAnswer, Outcome::Failed, "no_answer");
}

}  // namespace
