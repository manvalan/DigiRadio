// uses-cert: stamp-file GOLD D2BC-2F81-233A-CA30
/// @file
/// Host tests of the decision of the light sleep: one row per refusal, the
/// order of the refusals and the timer for each supply
/// (tasto-lungo-sonno.md, 4.2 and 4.5).

#include <gtest/gtest.h>

#include <optional>

#include "power/sleep_constants.hpp"
#include "power/sleep_plan.hpp"
#include "sleep_plan_test_constants.hpp"

namespace {

using power::ExternalPower;
using power::SleepFacts;
using power::SleepRefusal;
using namespace sleep_plan_test;

/// Facts with which the radio sleeps: confirmed, quiet, normal battery,
/// alert idle, no alarm, on an adapter.
// uses-cert: stamp GOLD 033A-B24C-54A2-F50A
SleepFacts quiet()
{
    SleepFacts facts;
    facts.image = boot::ImageTrust::Confirmed;
    facts.ota = storage::OtaActivity::Idle;
    facts.storage = power::StorageActivity::Quiet;
    facts.battery = power::BatteryState::Normal;
    facts.alert = power::AlertState::Idle;
    facts.supply = ExternalPower::Present;
    return facts;
}

/// Facts with every refusal at once.
// uses-cert: stamp GOLD 2BE3-217F-A1C9-BBF0
SleepFacts everythingWrong()
{
    SleepFacts facts;
    facts.image = boot::ImageTrust::OnTrial;
    facts.ota = storage::OtaActivity::Running;
    facts.storage = power::StorageActivity::Writing;
    facts.battery = power::BatteryState::Critical;
    facts.alert = power::AlertState::Active;
    facts.alarmIn = core::Delay<core::s>{0};
    return facts;
}

/// The refusal of those facts; the test fails if they sleep.
// uses-cert: stamp GOLD 0635-4B47-F200-9B88
SleepRefusal refusalOf(const SleepFacts& facts)
{
    const auto plan = power::planSleep(facts);
    EXPECT_FALSE(plan.has_value());
    return plan ? SleepRefusal::ShipModeOwned : plan.error();
}

/// The timer of those facts; the test fails if they are refused.
// uses-cert: stamp GOLD A1BD-FAF3-C249-FB2C
std::optional<core::Delay<core::s>> timerOf(const SleepFacts& facts)
{
    const auto plan = power::planSleep(facts);
    EXPECT_TRUE(plan.has_value());
    return plan ? plan->wakeAfter : std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 5D64-4460-6DAD-A2A2
TEST(PlanSleep, QuietFactsSleepWithNoTimer)
{
    EXPECT_EQ(timerOf(quiet()), std::nullopt);
}

// uses-cert: stamp GOLD 11C5-C6CD-9D7E-912A
TEST(PlanSleep, AnImageOnTrialNeverSleeps)
{
    SleepFacts facts = quiet();
    facts.image = boot::ImageTrust::OnTrial;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::TrialImage);
}

// uses-cert: stamp GOLD D3BD-780A-9583-98C4
TEST(PlanSleep, AnUpdateKeepsItAwake)
{
    SleepFacts facts = quiet();
    facts.ota = storage::OtaActivity::Running;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::OtaInProgress);
}

// uses-cert: stamp GOLD BFB2-1E9F-9AAB-63FE
TEST(PlanSleep, AWriteKeepsItAwake)
{
    SleepFacts facts = quiet();
    facts.storage = power::StorageActivity::Writing;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::StorageBusy);
}

// uses-cert: stamp GOLD 3CDD-EBBB-9D50-1752
TEST(PlanSleep, ACriticalBatteryIsLeftToTheCutOff)
{
    SleepFacts facts = quiet();
    facts.battery = power::BatteryState::Critical;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::BatteryCritical);
}

// uses-cert: stamp GOLD 788B-907A-122F-3B43
TEST(PlanSleep, AStuckAlertKeepsItAwake)
{
    SleepFacts facts = quiet();
    facts.alert = power::AlertState::Active;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::AlertStuck);
}

// uses-cert: stamp GOLD 20BF-7A56-01B6-928E
TEST(PlanSleep, AnAlarmInsideTheLeadKeepsItAwake)
{
    SleepFacts facts = quiet();
    facts.alarmIn = power::kAlarmWakeLead;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::AlarmSoon);
    facts.alarmIn = core::Delay<core::s>{0};
    EXPECT_EQ(refusalOf(facts), SleepRefusal::AlarmSoon);
    facts.alarmIn = power::kAlarmWakeLead + kOneS;
    EXPECT_EQ(timerOf(facts), kOneS);
}

// uses-cert: stamp GOLD D5CF-C079-77C4-51DF
TEST(PlanSleep, TheRefusalsComeInTheirOrder)
{
    SleepFacts facts = everythingWrong();
    EXPECT_EQ(refusalOf(facts), SleepRefusal::TrialImage);
    facts.image = boot::ImageTrust::Confirmed;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::OtaInProgress);
    facts.ota = storage::OtaActivity::Idle;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::StorageBusy);
    facts.storage = power::StorageActivity::Quiet;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::BatteryCritical);
    facts.battery = power::BatteryState::Normal;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::AlertStuck);
    facts.alert = power::AlertState::Idle;
    EXPECT_EQ(refusalOf(facts), SleepRefusal::AlarmSoon);
}

// uses-cert: stamp GOLD 2CB9-BF29-B63B-3A20
TEST(PlanSleep, AnExternalSupplyWakesForTheAlarmOnly)
{
    SleepFacts facts = quiet();
    facts.alarmIn = kNightAlarm;
    EXPECT_EQ(timerOf(facts), kNightAlarm - power::kAlarmWakeLead);
    facts.alarmIn = kAfterRecheck;
    EXPECT_EQ(timerOf(facts), kAfterRecheck - power::kAlarmWakeLead);
}

// uses-cert: stamp GOLD E70B-8BF2-8E7A-29E4
TEST(PlanSleep, OnTheBatteryOnlyTheRecheckWakes)
{
    SleepFacts facts = quiet();
    facts.supply = ExternalPower::Absent;
    facts.alarmIn = kNightAlarm;
    EXPECT_EQ(timerOf(facts), power::kSleepBatteryRecheck);
}

// uses-cert: stamp GOLD D439-B239-6318-B324
TEST(PlanSleep, AnUnknownSupplyCountsAsTheBattery)
{
    SleepFacts facts = quiet();
    facts.supply = ExternalPower::Unknown;
    EXPECT_EQ(timerOf(facts), power::kSleepBatteryRecheck);
}
