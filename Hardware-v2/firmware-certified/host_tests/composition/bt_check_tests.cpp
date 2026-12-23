// uses-cert: stamp-file GOLD 44F1-FC06-E7FC-CD86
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

/// An I2S input that is not at the rate of the DSP fails a ready module.
// uses-cert: stamp GOLD 7A9F-1A5F-A8FF-47A6
TEST_F(BtCheckTest, AnI2sRateOtherThanTheDspOneFails)
{
    cell_.set(BtStatus::Ready);
    tellI2sRate(composition_test::kWrongI2sRate);
    expect(BtStatus::Ready, Outcome::Failed, "i2s_rate_mismatch");
    cell_.set(BtStatus::Configuring);
    expect(BtStatus::Configuring, Outcome::Failed, "i2s_rate_mismatch");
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
