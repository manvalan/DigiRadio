// uses-cert: stamp-file GOLD 9EC3-02FF-AC49-342B
/// @file
/// Host tests of the command dispatcher.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "commands/command_dispatcher.hpp"
#include "gate_rig.hpp"
#include "power/analog_control.hpp"

namespace {

using commands::Channel;
using commands::CommandDispatcher;
using commands::CommandId;
using platform::PlatformError;

/// Time of the commands of these tests.
constexpr std::uint32_t kNowMs = 0;

/// Control that only counts what it is asked.
// uses-cert: stamp GOLD 3067-58AF-350D-DB64
class FakeAnalogControl final : public power::IAnalogControl {
public:
    // uses-cert: stamp GOLD 8EDE-3CFE-DF67-75A6
    platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        std::uint32_t /*nowMs*/) override
    {
        ++ons;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD 1637-97C1-E506-FFD5
    platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        ++offs;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD E985-8A05-1526-49E7
    power::AnalogStatus state(std::uint32_t /*nowMs*/) const override
    {
        ++reads;
        return {power::AnalogState::Off, power::Refusal::None};
    }

    int ons{0};
    int offs{0};
    mutable int reads{0};
    platform::CommandSource source{};
};

}  // namespace

// uses-cert: stamp GOLD 35B9-25D8-4688-B954
TEST(CommandDispatcher, GivesATokenExactlyWhenTheTableAllows)
{
    const CommandDispatcher dispatcher;
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        const auto id = static_cast<CommandId>(index);
        for (const Channel channel : {Channel::Http, Channel::Ble}) {
            EXPECT_EQ(dispatcher.token(id, channel).has_value(),
                      commands::allows(id, channel)
                          == commands::Verdict::Allowed);
        }
    }
}

// uses-cert: stamp GOLD 4B6B-8A15-6F65-7B40
TEST(CommandDispatcher, TheTokenNamesTheChannel)
{
    const CommandDispatcher dispatcher;

    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Http)->source(),
              platform::CommandSource::Http);
    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Ble)->source(),
              platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD B95D-0379-86D5-2A00
TEST(CommandDispatcher, AnalogOnOverHttpTurnsOn)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Http, control, kNowMs);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(control.ons, 1);
    EXPECT_EQ(control.offs, 0);
}

// uses-cert: stamp GOLD 9CCE-34A0-189A-A5C7
TEST(CommandDispatcher, AnalogOffOverBleTurnsOff)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOff, Channel::Ble, control, kNowMs);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(control.offs, 1);
    EXPECT_EQ(control.ons, 0);
    EXPECT_EQ(control.source, platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD DB67-4081-2D13-6E7C
TEST(CommandDispatcher, AnalogOnOverBleIsDeniedWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Ble, control, kNowMs);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD C3BA-A0B7-F265-9CE8
TEST(CommandDispatcher, AnotherCommandIsABadArgumentWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::Status, Channel::Http, control, kNowMs);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD EF3B-E7BA-C7A2-E4EB
TEST(CommandDispatcher, OnlyAnalogOnPowersTheRealDomain)
{
    platform_test::FakePowerDomain domain;
    power::AnalogControl control{
        domain.gate, power::ChargeSafety::fromBoot(power::StartupReport{})};
    const CommandDispatcher dispatcher;

    ASSERT_TRUE(dispatcher.handleAnalog(
        CommandId::AnalogOff, Channel::Http, control, kNowMs));
    EXPECT_FALSE(domain.rails.analogEnabled());
    ASSERT_TRUE(dispatcher.handleAnalog(
        CommandId::AnalogOn, Channel::Http, control, kNowMs));
    EXPECT_TRUE(domain.rails.analogEnabled());
}
