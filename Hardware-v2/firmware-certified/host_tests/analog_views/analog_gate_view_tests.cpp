// uses-cert: stamp-file GOLD AD72-1B73-5E09-0C00
/// @file
/// Host tests of the analog ports answered from the gate.

#include <cstdint>

#include <gtest/gtest.h>

#include "analog_views/analog_gate_view.hpp"
#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "power_test_constants.hpp"

namespace {

using platform_test::kExpectedSettleMs;
using platform_test::kPowerOnMs;

/// Clock whose reading the test sets.
// uses-cert: stamp GOLD E6D5-829D-FFAD-A396
class FakeClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD E70D-3E1A-B5B7-30A1
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{uptimeMs}};
    }

    std::uint32_t uptimeMs{kPowerOnMs};
};

/// The view over the fake power domain.
// uses-cert: stamp GOLD 6298-75BE-2524-8A07
struct ViewRig {
    /// Powers the domain on as a person's command would, at the clock time.
    // uses-cert: stamp GOLD 54DF-AB1E-355D-49C1
    void powerOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        const auto change = domain.gate.enableAnalog(command, clock.uptimeMs);
        EXPECT_TRUE(change.has_value());
    }

    /// What the port of the services answers.
    // uses-cert: stamp GOLD 7893-1246-C172-4C4A
    [[nodiscard]] bool services() const
    {
        const svc::IAnalogStatus& port = view;
        return port.analogOn();
    }

    /// What the port of the DSP answers.
    // uses-cert: stamp GOLD 5F84-A197-DD87-A831
    [[nodiscard]] bool processor() const
    {
        const dsp::IAnalogPower& port = view;
        return port.analogOn();
    }

    platform_test::FakePowerDomain domain;
    FakeClock clock;
    analog_views::AnalogGateView view{domain.gate, clock};
};

}  // namespace

// uses-cert: stamp GOLD 5337-C445-4587-5812
TEST(AnalogGateView, IsOffBeforeAnyCommandAndSwitchesNothing)
{
    const ViewRig rig;

    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());
    EXPECT_TRUE(rig.domain.enable.calls().empty());
}

// uses-cert: stamp GOLD 4332-851D-83EC-0C80
TEST(AnalogGateView, IsOnOnlyOnceTheDomainHasSettled)
{
    ViewRig rig;
    rig.powerOn();
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());

    rig.clock.uptimeMs = kPowerOnMs + kExpectedSettleMs;

    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}

// A failed cut leaves the rail on, as it is in the middle of a shutdown.
// uses-cert: stamp GOLD 2DF6-98FA-0370-16C9
TEST(AnalogGateView, IsOffAsSoonAsThePinsAreWithdrawn)
{
    ViewRig rig;
    rig.powerOn();
    rig.clock.uptimeMs = kPowerOnMs + kExpectedSettleMs;
    rig.domain.enable.failNext(platform::PlatformError::Driver);

    ASSERT_FALSE(rig.domain.gate.shutDown().has_value());

    EXPECT_TRUE(rig.domain.gate.analogEnabled());
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());
}

/// The boot confirmation reads the same gate.
// uses-cert: stamp GOLD D412-4522-0B96-37EF
TEST(AnalogGateView, AnswersTheBootConfirmationToo)
{
    ViewRig rig;
    const boot::IAnalogView& port = rig.view;
    rig.powerOn();
    rig.clock.uptimeMs = kPowerOnMs + kExpectedSettleMs;

    EXPECT_TRUE(port.analogOn());
    EXPECT_EQ(port.powerCycles(), 1U);
}

// uses-cert: stamp GOLD 5B49-5B02-827C-95ED
TEST(AnalogGateView, CountsThePowerOnsOfTheGate)
{
    ViewRig rig;
    const svc::IAnalogStatus& port = rig.view;
    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::ofPowerUps(0));

    rig.powerOn();

    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::ofPowerUps(1));
}
