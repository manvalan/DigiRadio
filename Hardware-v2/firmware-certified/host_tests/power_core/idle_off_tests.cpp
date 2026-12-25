// uses-cert: stamp-file GOLD 55DD-1139-E592-3373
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
// uses-cert: stamp GOLD 7BB4-6CE4-8E4C-A629
core::Instant<core::ms> at(Ms time)
{
    return core::Instant<core::ms>{time};
}

/// On battery, powered, open output, nobody linked.
constexpr ListeningReadings kAlone{AnalogState::On, SpeakerState::NoSpeaker,
                                   OutputMode::Open, SupplyKind::Battery};

/// kAlone with another speaker state.
// uses-cert: stamp GOLD 81B4-EC13-189A-2550
ListeningReadings saying(SpeakerState speaker)
{
    ListeningReadings readings = kAlone;
    readings.speaker = speaker;
    return readings;
}

/// Inputs past every time limit.
// uses-cert: stamp GOLD 5E6C-5D5B-0404-6EA3
IdleInputs late(const ListeningReadings& readings)
{
    return {readings, power::kIdleOffDelay, IdleOffRule::Enabled};
}

/// One row of the truth table.
// uses-cert: stamp GOLD 4171-9947-4972-0C38
struct Row {
    SpeakerState speaker;
    ListeningState state;
    IdleVerdict verdict;
};

/// The verdict of one more observation.
// uses-cert: stamp GOLD E2D6-C1DD-18D2-9847
IdleVerdict observed(power::IdleOffPolicy& policy,
                     const ListeningReadings& readings, Ms time)
{
    policy.observe(readings, at(time));
    return policy.step().verdict;
}

}  // namespace

// uses-cert: stamp GOLD 8B69-85E9-F149-2C3F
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
// uses-cert: stamp GOLD 6BB7-119F-8A05-CC42
TEST(IdleRule, UnknownListensEvenInStandby)
{
    IdleInputs inputs = late(saying(SpeakerState::Unknown));
    inputs.readings.output = OutputMode::Standby;
    inputs.idleFor = power::kIdleOffDelay * 2;
    EXPECT_EQ(power::judgeListening(inputs), ListeningState::Listening);
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// The shipped rule: the owner has not asked for the idle switch-off.
// uses-cert: stamp GOLD C2FB-081C-0686-BF59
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

// uses-cert: stamp GOLD 4A1D-2013-B9C9-1954
TEST(IdleRule, UsbNeverSwitchesOff)
{
    IdleInputs inputs = late(kAlone);
    inputs.readings.supply = SupplyKind::Usb;
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// uses-cert: stamp GOLD DF0F-E5FD-302D-BE85
TEST(IdleRule, StandbyIsNotListenedTo)
{
    IdleInputs inputs = late(saying(SpeakerState::Listening));
    inputs.readings.output = OutputMode::Standby;
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::SwitchOff);
}

// uses-cert: stamp GOLD B403-963C-1FF3-1021
TEST(IdleRule, ShortOfTheDelayKeeps)
{
    IdleInputs inputs = late(kAlone);
    inputs.idleFor = power::kIdleOffDelay - Ms{1};
    EXPECT_EQ(power::decideIdle(inputs), IdleVerdict::Keep);
}

// uses-cert: stamp GOLD DDEB-3136-D0CA-D829
TEST(IdleRule, OffAndSettlingAreNamed)
{
    ListeningReadings readings = kAlone;
    readings.analog = AnalogState::Off;
    EXPECT_EQ(power::judgeListening(late(readings)), ListeningState::Off);
    readings.analog = AnalogState::Settling;
    EXPECT_EQ(power::judgeListening(late(readings)),
              ListeningState::Starting);
}

// uses-cert: stamp GOLD 7AEF-B7B7-82FA-0015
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

// uses-cert: stamp GOLD 253A-0030-567B-434D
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

// uses-cert: stamp GOLD 19CD-7564-A96E-5075
TEST(IdlePolicy, AClockGoneBackStartsAgain)
{
    power::IdleOffPolicy policy{IdleOffRule::Enabled};
    policy.observe(kAlone, at(power::kIdleOffDelay));
    policy.observe(kAlone, at(Ms{0}));
    EXPECT_EQ(policy.remaining(at(Ms{0})), power::kIdleOffDelay);
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::SwitchOff);
}

// uses-cert: stamp GOLD 1328-11BB-AE24-1E30
TEST(IdlePolicy, RestartGivesTheWholeDelayAgain)
{
    power::IdleOffPolicy policy{IdleOffRule::Enabled};
    policy.observe(kAlone, at(Ms{0}));
    policy.restart();
    EXPECT_EQ(observed(policy, kAlone, power::kIdleOffDelay),
              IdleVerdict::Keep);
}
