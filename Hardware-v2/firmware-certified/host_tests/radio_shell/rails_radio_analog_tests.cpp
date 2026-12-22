// uses-cert: stamp-file GOLD 2A42-D713-4D37-A271
/// @file
/// Host tests of the analog side as the radio sees it.

#include <gtest/gtest.h>

#include "../boot_shell/fake_timing_apis.hpp"
#include "../platform_core/command_key_for_tests.hpp"
#include "../platform_core/gate_rig.hpp"
#include "radio_shell/rails_radio_analog.hpp"

namespace {

using platform_test::CommandKeyForTests;

/// Powers the domain as a person's command would, at time zero.
// uses-cert: stamp GOLD 5D8F-7416-3140-4DF4
void powerOn(platform::AnalogGate& gate)
{
    const platform::ExplicitCommand command =
        platform::CommandAuthority::fromCommand(
            CommandKeyForTests::make(), platform::CommandSource::Http);
    ASSERT_TRUE(gate.enableAnalog(command, 0).has_value());
}

}  // namespace

/// Off until powered and settled; asking powers nothing.
// uses-cert: stamp GOLD 74DC-92C1-2B8B-4734
TEST(RailsRadioAnalog, FollowsTheGate)
{
    platform_test::FakePowerDomain domain;
    boot_shell_test::FakeTimeline clock;
    const radio_shell::RailsRadioAnalog analog(domain.gate, clock);
    EXPECT_FALSE(analog.analogOn());
    EXPECT_TRUE(domain.enable.calls().empty());
    powerOn(domain.gate);
    EXPECT_FALSE(analog.analogOn());
    clock.setNowMs(platform::kAnalogSettleMs);
    EXPECT_TRUE(analog.analogOn());
    EXPECT_EQ(analog.powerCycles(), 1);
}

/// A shutdown takes the domain away.
// uses-cert: stamp GOLD 36A4-CF6B-ABAD-FDCF
TEST(RailsRadioAnalog, OffAfterAShutdown)
{
    platform_test::FakePowerDomain domain;
    boot_shell_test::FakeTimeline clock;
    const radio_shell::RailsRadioAnalog analog(domain.gate, clock);
    powerOn(domain.gate);
    clock.setNowMs(platform::kAnalogSettleMs);
    ASSERT_TRUE(domain.gate.shutDown().has_value());
    EXPECT_FALSE(analog.analogOn());
}
