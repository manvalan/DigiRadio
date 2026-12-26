// uses-cert: stamp-file GOLD D5E5-F547-3C5A-856F
/// @file
/// Host tests of the battery shutdown as a step of the services loop.

#include <gtest/gtest.h>

#include <expected>
#include <string>
#include <vector>

#include "composition/boot_state_trial.hpp"
#include "composition/ship_mode_job.hpp"
#include "power/power_constants.hpp"
#include "power/ship_mode_constants.hpp"
#include "ship_fakes.hpp"
#include "site_read_fakes.hpp"
#include "toggle_fakes.hpp"

namespace {

using composition::ShipModeSwitch;
using boot::ModemSaving;
using power::ShipState;
using Ms = core::Delay<core::ms>;
using Instant = core::Instant<core::ms>;

/// The first round of these tests: past the trial gate.
const Instant kFirst{power::kShipTrialGate};
/// One round of the services loop.
constexpr Ms kRound = power::kPowerPoll;
/// Long enough for a whole shutdown that the board outlives.
constexpr Ms kLong = power::kShipAfterCritical + power::kShipWait +
    power::kShipWait;

/// Records the savings the modem is given.
// uses-cert: stamp GOLD C800-F4A4-1D53-5D7A
class RecordingModem final : public boot::IModemPower {
public:
    // uses-cert: stamp GOLD 6112-81E0-8EC5-B8B7
    [[nodiscard]] std::expected<boot::ModemSaving, boot::BootError> saving()
        const override
    {
        return now;
    }

    // uses-cert: stamp GOLD 5B5C-1241-4D21-8A55
    [[nodiscard]] std::expected<void, boot::BootError> setSaving(
        boot::ModemSaving saving) override
    {
        now = saving;
        given.push_back(saving);
        return {};
    }

    /// The saving that holds; the driver starts with none.
    boot::ModemSaving now{boot::ModemSaving::None};
    /// Every saving set, in order.
    std::vector<boot::ModemSaving> given;
};

/// The ports of the sequence, with a log shared by the charger and trace.
// uses-cert: stamp GOLD C2F4-2F00-89CF-B589
struct ShipPortsRig {
    std::vector<std::string> log;
    power_test::FakeShipControl charger{log};
    power_test::FakeShutdownTrace trace{log};
    power::BatteryLatch battery;
    power_test::FakeUpdate update;
    power_test::FakeImageTrial trial;
};

/// The job over the real sequence.
// uses-cert: stamp GOLD ABA0-44BF-F904-434A
struct JobRig : ShipPortsRig {
    power::ShipModeEntry entry{{charger, trace}, {battery, update, trial}};
    button_test::FakeDomain domain;
    RecordingModem modem;

    /// Rounds kRound apart from kFirst, both ends included.
    // uses-cert: stamp GOLD 4686-38FA-7D9A-961D
    void run(composition::ShipModeJob& job, Ms from, Ms to)
    {
        for (Ms time = from; time <= to; time = time + kRound) {
            job.tick(kFirst + time);
        }
    }

    /// A job built in or out.
    // uses-cert: stamp GOLD 2E70-B4A0-AF64-AB00
    [[nodiscard]] composition::ShipModeJob job(ShipModeSwitch switched)
    {
        return composition::ShipModeJob{{entry, domain, modem, switched}};
    }
};

// uses-cert: stamp GOLD AF87-1AA5-A479-3613
TEST(ShipModeJob, StartsOnlyWithTheDomainOff)
{
    JobRig rig;
    auto job = rig.job(ShipModeSwitch::On);
    rig.battery.note(power::BatteryState::Critical);
    rig.domain.now = power::AnalogState::On;
    rig.run(job, Ms{0}, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_TRUE(rig.log.empty());
    rig.domain.now = power::AnalogState::Off;
    rig.run(job, kLong + kRound, kLong + kLong);
    EXPECT_NE(rig.entry.state(), ShipState::Idle);
}

// uses-cert: stamp GOLD 328B-8349-23A8-3519
TEST(ShipModeJob, RunsToItsEndOnceStarted)
{
    JobRig rig;
    auto job = rig.job(ShipModeSwitch::On);
    rig.battery.note(power::BatteryState::Critical);
    rig.run(job, Ms{0}, power::kShipAfterCritical + kRound);
    ASSERT_EQ(rig.entry.state(), ShipState::Delaying);
    rig.domain.now = power::AnalogState::On;
    rig.run(job, power::kShipAfterCritical + kRound + kRound, kLong + kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Refused);
}

// uses-cert: stamp GOLD AA2B-3FD2-96AF-CBA5
TEST(ShipModeJob, AsksModemSleepWhenRefused)
{
    JobRig rig;
    auto job = rig.job(ShipModeSwitch::On);
    rig.battery.note(power::BatteryState::Critical);
    const Ms waiting = power::kShipAfterCritical + power::kShipWait;
    rig.run(job, Ms{0}, waiting);
    EXPECT_TRUE(rig.modem.given.empty());
    rig.run(job, waiting + kRound, kLong + kLong);
    ASSERT_EQ(rig.entry.state(), ShipState::Refused);
    EXPECT_EQ(rig.modem.given,
              std::vector<ModemSaving>{ModemSaving::Minimum});
}

// uses-cert: stamp GOLD 7173-5846-8067-C966
TEST(ShipModeJob, RestoresTheModemWhenVbusEndsTheRefusal)
{
    JobRig rig;
    auto job = rig.job(ShipModeSwitch::On);
    rig.battery.note(power::BatteryState::Critical);
    rig.run(job, Ms{0}, kLong + kLong);
    ASSERT_EQ(rig.modem.given.size(), 1U);
    rig.charger.input = power::VbusPresence::Present;
    const Ms back = kLong + kLong + kRound;
    rig.run(job, back, back + kRound);
    EXPECT_EQ(rig.modem.given,
              (std::vector<ModemSaving>{ModemSaving::Minimum,
                                        ModemSaving::None}));
}

// uses-cert: stamp GOLD F756-56E4-9551-4F56
TEST(ShipModeJob, DoesNothingWhenItIsNotBuiltIn)
{
    JobRig rig;
    auto job = rig.job(ShipModeSwitch::Off);
    rig.battery.note(power::BatteryState::Critical);
    rig.run(job, Ms{0}, kLong + kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 58F6-5FC0-9A73-384A
TEST(BootStateTrial, IsOnTrialOnlyWhilePendingVerification)
{
    composition_test::FakeImageState state;
    const composition::BootStateTrial trial{state};
    EXPECT_TRUE(trial.onTrial());
    state.state = boot::BootImageState::Valid;
    EXPECT_FALSE(trial.onTrial());
    state.state = boot::BootImageState::Other;
    EXPECT_FALSE(trial.onTrial());
}

}  // namespace
