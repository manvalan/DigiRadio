// uses-cert: stamp-file GOLD 38E5-F6A7-AB3D-7D7C
/// @file
/// Host tests of the idle switch-off rule and of its times.

#include <gtest/gtest.h>

#include "../composition/idle_test_constants.hpp"
#include "power/idle_off.hpp"

namespace {

using power::AnalogState;
using power::IdleInputs;
using power::IdleOffRule;
using power::IdleVerdict;
using power::ListeningReadings;
using power::ListeningState;
using power::OutputMode;
using power::SpeakerState;
using power::SupplyKind;

using Ms = core::Delay<core::ms>;
using idle_test::kOneHour;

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
// uses-cert: stamp GOLD 3BF6-9C1F-A27C-BB53
IdleInputs late(const ListeningReadings& readings)
{
    return {readings, power::kIdleOffDelay, IdleOffRule::Enabled};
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

// uses-cert: stamp GOLD 70D8-B139-C250-9F38
TEST(IdleRule, EachSpeakerStatePastTheTimes)
{
    const Row rows[]{
        {SpeakerState::Unknown, ListeningState::Listening,
         IdleVerdict::Keep},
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

// Nothing known from the speaker never leads to a switch-off.
// uses-cert: stamp GOLD 4441-059E-99CD-5A7C
TEST(IdleRule, UnknownListensEvenInStandby)
{
    IdleInputs inputs = late(saying(SpeakerState::Unknown));
    inputs.readings.output = OutputMode::Standby;
    inputs.idleFor = power::kIdleOffDelay * 2;
    EXPECT_EQ(power::judgeListening(inputs), ListeningState::Listening);
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// The shipped rule: the owner has not asked for the idle switch-off.
// uses-cert: stamp GOLD 9DDA-2266-6990-7926
TEST(IdleRule, ShippedDisabledKeepsAnHourAlone)
{
    EXPECT_EQ(power::kIdleOffEnabled, IdleOffRule::Disabled);
    const IdleInputs inputs{kAlone, kOneHour};
    EXPECT_EQ(power::judgeListening(inputs), ListeningState::Idle);
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
    power::IdleOffPolicy policy;
    EXPECT_EQ(observed(policy, kAlone, Ms{0}), IdleVerdict::Keep);
    EXPECT_FALSE(policy.remaining(at(Ms{0})));
    EXPECT_EQ(observed(policy, kAlone, kOneHour), IdleVerdict::Keep);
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

// uses-cert: stamp GOLD F450-ECEF-FE70-1B4F
TEST(IdlePolicy, AsksOnceForAnIdlePeriod)
{
    power::IdleOffPolicy policy{IdleOffRule::Enabled};
    EXPECT_EQ(observed(policy, kAlone, Ms{0}), IdleVerdict::Keep);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay - Ms{1}),
              IdleVerdict::Keep);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::SwitchOff);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay * 2),
              IdleVerdict::Keep);
    EXPECT_FALSE(policy.remaining(at(power::kIdleOffDelay * 2)));
}

// uses-cert: stamp GOLD D29B-2679-9103-9ED4
TEST(IdlePolicy, ListeningAndUsbEndThePeriod)
{
    ListeningReadings fed = kAlone;
    fed.supply = SupplyKind::Usb;
    for (const auto& end : {saying(SpeakerState::Listening), fed}) {
        power::IdleOffPolicy policy{IdleOffRule::Enabled};
        policy.observe(kAlone, at(Ms{0}));
        policy.observe(end, at(Ms{1}));
        EXPECT_FALSE(policy.remaining(at(Ms{1})));
        EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
                  IdleVerdict::Keep);
        EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay * 2),
                  IdleVerdict::SwitchOff);
    }
}

// uses-cert: stamp GOLD E702-A409-D9E0-98E3
TEST(IdlePolicy, AClockGoneBackStartsAgain)
{
    power::IdleOffPolicy policy{IdleOffRule::Enabled};
    policy.observe(kAlone, at(power::kIdleOffDelay));
    policy.observe(kAlone, at(Ms{0}));
    EXPECT_EQ(policy.remaining(at(Ms{0})), power::kIdleOffDelay);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::SwitchOff);
}

// uses-cert: stamp GOLD E694-C141-15B6-19B1
TEST(IdlePolicy, RestartGivesTheWholeDelayAgain)
{
    power::IdleOffPolicy policy{IdleOffRule::Enabled};
    policy.observe(kAlone, at(Ms{0}));
    policy.restart();
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::Keep);
}
