// uses-cert: stamp-file GOLD A969-498E-E787-CAEC
/// @file
/// The analog gate while the board is about to reboot.

#include <gtest/gtest.h>

#include "../power_core/person_command.hpp"
#include "gate_rig.hpp"
#include "platform/analog_gate.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::PlatformError;
using power_test::command;
using platform_test::FakePowerDomain;
using platform_test::kPowerOn;

/// True when neither the enable line nor any analog pin was touched.
// uses-cert: stamp GOLD 8CF4-03AA-0878-6E4D
bool untouched(const FakePowerDomain& domain)
{
    return domain.enable.calls().empty() &&
           std::ranges::all_of(domain.analog.pins, [](const auto& pin) {
               return pin.calls().empty();
           });
}

}  // namespace

// A board about to reboot powers nothing: not a pin is touched.
// uses-cert: stamp GOLD 22E6-A4C0-30C2-AB43
TEST(AnalogGateRestart, APendingRestartRefusesThePowerOnTouchingNoPin)
{
    FakePowerDomain domain;
    domain.restart.value = boot::RestartPending::Yes;

    const auto answer = domain.gate.enableAnalog(command(), kPowerOn);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::RestartPending);
    EXPECT_TRUE(untouched(domain));
    EXPECT_FALSE(domain.gate.analogEnabled());
    EXPECT_EQ(domain.gate.powerEpoch(), core::PowerEpoch::first());
}

// Without a pending restart the power-on is the usual one.
// uses-cert: stamp GOLD EF1E-2743-86E0-3029
TEST(AnalogGateRestart, PowersOnAsUsualWithNoRestartPending)
{
    FakePowerDomain domain;

    EXPECT_EQ(domain.gate.enableAnalog(command(), kPowerOn),
              platform::PowerChange::PoweredOn);

    EXPECT_TRUE(domain.gate.analogEnabled());
    EXPECT_EQ(domain.enable.outputLevel(), core::PinLevel::High);
}

// The switch-off is never refused.
// uses-cert: stamp GOLD B0AD-686D-2B47-855E
TEST(AnalogGateRestart, ShutsDownWithARestartPending)
{
    FakePowerDomain domain;
    ASSERT_TRUE(
        domain.gate.enableAnalog(command(), kPowerOn).has_value());
    domain.restart.value = boot::RestartPending::Yes;

    EXPECT_TRUE(domain.gate.shutDown().has_value());

    EXPECT_FALSE(domain.gate.analogEnabled());
    EXPECT_EQ(domain.enable.outputLevel(), core::PinLevel::Low);
}
