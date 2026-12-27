// uses-cert: stamp-file GOLD 5A37-3900-9D92-18B0
/// @file
/// Host tests of the facts of the sleep, each read from its owner
/// (tasto-lungo-sonno.md, P7).

#include <gtest/gtest.h>

#include <optional>

#include "composition/sleep_facts_source.hpp"
#include "power/external_power.hpp"
#include "power/power_constants.hpp"
#include "power/sleep_constants.hpp"
#include "sleep_coordinator_test_constants.hpp"
#include "storage_core/fake_ota_state.hpp"

namespace {

using core::Instant;

/// The running image in the state the test chose.
// uses-cert: stamp GOLD 0988-4946-C792-DF68
class FakeImage final : public boot::IBootStateQuery {
public:
    /// The chosen state.
    // uses-cert: stamp GOLD 5227-167A-9BCE-EC87
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state;
    }

    /// Confirmed unless the test says otherwise.
    boot::BootImageState state{boot::BootImageState::Valid};
};

/// The next alarm the test chose.
// uses-cert: stamp GOLD 9548-819E-2C36-C11A
class FakeAlarms final : public svc::INextAlarmView {
public:
    /// The chosen delay, whatever the instant.
    // uses-cert: stamp GOLD 97EA-E80A-B4B7-6328
    [[nodiscard]] std::optional<core::Delay<core::s>> nextIn(
        Instant<core::ms> /*at*/) const override
    {
        return next;
    }

    /// None unless the test sets one.
    std::optional<core::Delay<core::s>> next;
};

/// Every owner, and the source over them.
// uses-cert: stamp GOLD 520F-E0B1-CA68-10D5
struct FactsRig {
    /// The image.
    FakeImage image;
    /// The update.
    storage_test::FakeOtaState ota;
    /// The filesystem.
    storage::FsAccess fs;
    /// The power task's cell.
    power::PowerStatusCell power;
    /// The alarms.
    FakeAlarms alarms;
    /// The source under test.
    composition::SleepFactsSource source{{image, ota, fs, power, alarms}};

    /// A round of the power task at that instant, with that input, alert
    /// and battery.
    // uses-cert: stamp GOLD 58EE-88EF-9D8F-E167
    void round(Instant<core::ms> at, power::InputSource input,
               power::AlertState alert)
    {
        power::PowerStatus status;
        status.alert = alert;
        status.reading = power::ChargerReading{
            .status = {.phase = power::ChargePhase::NotCharging,
                       .input = power::InputPower::Good,
                       .faults = {},
                       .source = input},
            .takenAt = at};
        power.onRound(status, {});
    }
};

/// The instant of the tests.
constexpr Instant<core::ms> kNow{core::Delay<core::ms>{0}};

}  // namespace

// uses-cert: stamp GOLD EF6E-AD85-A499-813C
TEST(SleepFactsSource, TheImageIsConfirmedOnlyWhenValid)
{
    FactsRig rig;
    EXPECT_EQ(rig.source.read(kNow).image, boot::ImageTrust::Confirmed);
    rig.image.state = boot::BootImageState::PendingVerify;
    EXPECT_EQ(rig.source.read(kNow).image, boot::ImageTrust::OnTrial);
    rig.image.state = boot::BootImageState::Other;
    EXPECT_EQ(rig.source.read(kNow).image, boot::ImageTrust::OnTrial);
}

// uses-cert: stamp GOLD C34F-ABF0-E8D6-E46C
TEST(SleepFactsSource, AnUpdateAndAFormatAreSeen)
{
    FactsRig rig;
    EXPECT_EQ(rig.source.read(kNow).ota, storage::OtaActivity::Idle);
    EXPECT_EQ(rig.source.read(kNow).storage, power::StorageActivity::Quiet);
    rig.ota.running = true;
    storage::FsSnapshot formatting;
    formatting.state = storage::FsState::Formatting;
    rig.fs.box().publish(formatting);

    const power::SleepFacts facts = rig.source.read(kNow);

    EXPECT_EQ(facts.ota, storage::OtaActivity::Running);
    EXPECT_EQ(facts.storage, power::StorageActivity::Writing);
}

// uses-cert: stamp GOLD 6FC4-3F95-D327-8605
TEST(SleepFactsSource, BeforeTheFirstRoundThePowerIsUnknown)
{
    FactsRig rig;
    const power::SleepFacts facts = rig.source.read(kNow);

    EXPECT_EQ(facts.alert, power::AlertState::Unknown);
    EXPECT_EQ(facts.battery, power::BatteryState::Unknown);
    EXPECT_EQ(facts.supply, power::ExternalPower::Unknown);
}

// uses-cert: stamp GOLD 39A7-9505-D2B2-5DB5
TEST(SleepFactsSource, ThePowerComesFromTheLastRound)
{
    FactsRig rig;
    rig.round(kNow, power::InputSource::Adapter, power::AlertState::Active);
    rig.power.onBattery(power::BatteryState::Critical);

    const power::SleepFacts facts = rig.source.read(kNow);

    EXPECT_EQ(facts.alert, power::AlertState::Active);
    EXPECT_EQ(facts.battery, power::BatteryState::Critical);
    EXPECT_EQ(facts.supply, power::ExternalPower::Present);
    const auto old = kNow + power::kExternalPowerFresh + sleep_test::kOneMs;
    EXPECT_EQ(rig.source.read(old).supply, power::ExternalPower::Unknown);
}

// uses-cert: stamp GOLD 9255-FBD1-3970-B837
TEST(SleepFactsSource, TheAlarmIsTheNextThatTurnsTheRadioOn)
{
    FactsRig rig;
    EXPECT_EQ(rig.source.read(kNow).alarmIn, std::nullopt);
    rig.alarms.next = power::kSleepBatteryRecheck;
    EXPECT_EQ(rig.source.read(kNow).alarmIn, power::kSleepBatteryRecheck);
}
