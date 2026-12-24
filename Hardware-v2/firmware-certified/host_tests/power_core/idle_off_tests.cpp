// uses-cert: stamp-file GOLD 9087-9EE6-3385-73A0
/// @file
/// Host tests of the idle switch-off rule and of its times.

#include <gtest/gtest.h>

#include "power/idle_off.hpp"

namespace {

using power::AnalogState;
using power::IdleInputs;
using power::IdleVerdict;
using power::ListeningReadings;
using power::ListeningState;
using power::OutputMode;
using power::SpeakerState;
using power::SupplyKind;

using Ms = core::Delay<core::ms>;

/// The clock reading this long after the boot.
// uses-cert: stamp GOLD 15C3-559F-0EAA-B104
core::Instant<core::ms> at(Ms time)
{
    return core::Instant<core::ms>{time};
}

/// On battery, powered, open output, nobody linked.
constexpr ListeningReadings kAlone{AnalogState::On, SpeakerState::NoSpeaker,
                                   OutputMode::Open, SupplyKind::Battery};

/// kAlone with another speaker state.
// uses-cert: stamp GOLD E42E-122C-3FFE-BAC7
ListeningReadings saying(SpeakerState speaker)
{
    ListeningReadings readings = kAlone;
    readings.speaker = speaker;
    return readings;
}

/// Inputs past every time limit.
// uses-cert: stamp GOLD 54FD-72E1-3866-5A9F
IdleInputs late(const ListeningReadings& readings)
{
    return {readings, power::kIdleOffDelay, power::kIdleOffDelay};
}

/// One row of the truth table.
// uses-cert: stamp GOLD 85F4-627F-7A85-0306
struct Row {
    SpeakerState speaker;
    ListeningState state;
    IdleVerdict verdict;
};

/// The verdict of one more observation.
// uses-cert: stamp GOLD FCC7-32A4-6B89-98FD
IdleVerdict observed(power::IdleOffPolicy& policy,
                     const ListeningReadings& readings, Ms time)
{
    policy.observe(readings, at(time));
    return policy.step().verdict;
}

}  // namespace

// uses-cert: stamp GOLD 1500-2A8F-EF72-7AD2
TEST(IdleRule, EachSpeakerStatePastTheTimes)
{
    const Row rows[]{
        {SpeakerState::Unknown, ListeningState::Idle, IdleVerdict::SwitchOff},
        {SpeakerState::NoSpeaker, ListeningState::Idle,
         IdleVerdict::SwitchOff},
        {SpeakerState::Linked, ListeningState::Idle, IdleVerdict::SwitchOff},
        {SpeakerState::Paused, ListeningState::Idle, IdleVerdict::SwitchOff},
        {SpeakerState::Listening, ListeningState::Listening,
         IdleVerdict::Keep}};
    for (const Row& row : rows) {
        const IdleInputs inputs = late(saying(row.speaker));
        EXPECT_EQ(power::judgeListening(inputs), row.state);
        EXPECT_EQ(power::decideIdle(inputs), row.verdict);
    }
}

// uses-cert: stamp GOLD A75B-EA46-1A87-52B7
TEST(IdleRule, UnknownListensOnlyWithinTheGrace)
{
    IdleInputs inputs = late(saying(SpeakerState::Unknown));
    inputs.sinceOn = power::kListenGrace - Ms{1};
    EXPECT_EQ(power::judgeListening(inputs), ListeningState::Listening);
    inputs.sinceOn = power::kListenGrace;
    EXPECT_EQ(power::judgeListening(inputs), ListeningState::Idle);
}

// uses-cert: stamp GOLD 0F19-BD78-E92B-20CD
TEST(IdleRule, UsbNeverSwitchesOff)
{
    IdleInputs inputs = late(kAlone);
    inputs.readings.supply = SupplyKind::Usb;
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// uses-cert: stamp GOLD C04B-77E1-1948-AA14
TEST(IdleRule, StandbyIsNotListenedTo)
{
    IdleInputs inputs = late(saying(SpeakerState::Listening));
    inputs.readings.output = OutputMode::Standby;
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::SwitchOff);
}

// uses-cert: stamp GOLD 891E-8C2C-B84F-33ED
TEST(IdleRule, ShortOfTheDelayKeeps)
{
    IdleInputs inputs = late(kAlone);
    inputs.idleFor = power::kIdleOffDelay - Ms{1};
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// uses-cert: stamp GOLD 2CFE-F281-DADC-3EA6
TEST(IdleRule, ToslinkRuleCanCountAsListening)
{
    IdleInputs inputs = late(kAlone);
    inputs.toslink = power::ToslinkRule::Listening;
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// uses-cert: stamp GOLD 1870-1275-848E-35FE
TEST(IdleRule, OffAndSettlingAreNamed)
{
    ListeningReadings readings = kAlone;
    readings.analog = AnalogState::Off;
    EXPECT_EQ(power::judgeListening(late(readings)), ListeningState::Off);
    readings.analog = AnalogState::Settling;
    EXPECT_EQ(power::judgeListening(late(readings)),
              ListeningState::Starting);
}

// uses-cert: stamp GOLD 939A-C108-2C01-60F1
TEST(IdlePolicy, AsksOnceForAnIdlePeriod)
{
    power::IdleOffPolicy policy;
    EXPECT_EQ(observed(policy, kAlone, Ms{0}), IdleVerdict::Keep);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay - Ms{1}),
              IdleVerdict::Keep);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::SwitchOff);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay * 2),
              IdleVerdict::Keep);
    EXPECT_FALSE(policy.remaining(at(power::kIdleOffDelay * 2)));
}

// uses-cert: stamp GOLD 2F60-15F4-C30A-8E3C
TEST(IdlePolicy, ListeningAndUsbEndThePeriod)
{
    ListeningReadings fed = kAlone;
    fed.supply = SupplyKind::Usb;
    for (const auto& end : {saying(SpeakerState::Listening), fed}) {
        power::IdleOffPolicy policy;
        policy.observe(kAlone, at(Ms{0}));
        policy.observe(end, at(Ms{1}));
        EXPECT_FALSE(policy.remaining(at(Ms{1})));
        EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
                  IdleVerdict::Keep);
        EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay * 2),
                  IdleVerdict::SwitchOff);
    }
}

// uses-cert: stamp GOLD 0FEF-1609-FBEC-1105
TEST(IdlePolicy, AClockGoneBackStartsAgain)
{
    power::IdleOffPolicy policy;
    policy.observe(kAlone, at(power::kIdleOffDelay));
    policy.observe(kAlone, at(Ms{0}));
    EXPECT_EQ(policy.remaining(at(Ms{0})), power::kIdleOffDelay);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::SwitchOff);
}

// uses-cert: stamp GOLD ADD6-56D1-EA98-59AC
TEST(IdlePolicy, RestartGivesTheWholeDelayAgain)
{
    power::IdleOffPolicy policy;
    policy.observe(kAlone, at(Ms{0}));
    policy.restart();
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::Keep);
}
