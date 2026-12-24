// uses-cert: stamp-file GOLD 709C-8916-39E6-7D3B
/// @file
/// Host tests of the analog ports answered from the gate.

#include <gtest/gtest.h>

#include "analog_views/analog_gate_view.hpp"
#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "power_test_constants.hpp"

namespace {

using platform_test::kExpectedSettle;
using platform_test::kFourWeeks;
using platform_test::kPowerOn;
using platform_test::kTurnOf32Bits;

/// Clock whose reading the test sets.
// uses-cert: stamp GOLD E337-DFAC-A49A-7DB8
class FakeClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 31B1-5F37-B6B3-A184
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return uptime;
    }

    core::Instant<core::ms> uptime{kPowerOn};
};

/// The view over the fake power domain.
// uses-cert: stamp GOLD 3B69-22F4-0E72-7F42
struct ViewRig {
    /// Powers the domain on as a person's command would, at the clock time.
    // uses-cert: stamp GOLD 592A-0DAC-FEBD-4E65
    void powerOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        const auto change = domain.gate.enableAnalog(command, clock.now());
        EXPECT_TRUE(change.has_value());
    }

    /// What the gate answers at the clock time.
    // uses-cert: stamp GOLD EC6C-8A74-6A4B-CFC6
    [[nodiscard]] bool pinsUsable() const
    {
        return domain.gate.mayUseAnalogPins(clock.now());
    }

    /// What the port of the services answers.
    // uses-cert: stamp GOLD DE65-2C5D-E17B-4C87
    [[nodiscard]] bool services() const
    {
        const svc::IAnalogStatus& port = view;
        return port.analogOn();
    }

    /// What the port of the DSP answers.
    // uses-cert: stamp GOLD 4551-99FA-E571-BDDE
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

// uses-cert: stamp GOLD 3077-337D-01AB-B75D
TEST(AnalogGateView, IsOffBeforeAnyCommandAndSwitchesNothing)
{
    const ViewRig rig;

    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());
    EXPECT_TRUE(rig.domain.enable.calls().empty());
}

// uses-cert: stamp GOLD ABB7-896D-E88E-F6C1
TEST(AnalogGateView, IsOnOnlyOnceTheDomainHasSettled)
{
    ViewRig rig;
    rig.powerOn();
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());

    rig.clock.uptime = kPowerOn + kExpectedSettle;

    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}

// A failed cut leaves the rail on, as it is in the middle of a shutdown.
// uses-cert: stamp GOLD 0762-6072-71AB-D91C
TEST(AnalogGateView, IsOffAsSoonAsThePinsAreWithdrawn)
{
    ViewRig rig;
    rig.powerOn();
    rig.clock.uptime = kPowerOn + kExpectedSettle;
    rig.domain.enable.failNext(platform::PlatformError::Driver);

    ASSERT_FALSE(rig.domain.gate.shutDown().has_value());

    EXPECT_TRUE(rig.domain.gate.analogEnabled());
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());
}

/// The boot confirmation reads the same gate.
// uses-cert: stamp GOLD 8CDB-9338-BE88-22B2
TEST(AnalogGateView, AnswersTheBootConfirmationToo)
{
    ViewRig rig;
    const boot::IAnalogView& port = rig.view;
    rig.powerOn();
    rig.clock.uptime = kPowerOn + kExpectedSettle;

    EXPECT_TRUE(port.analogOn());
    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first().next());
}

/// The owner of the shared SPI host reads the same gate.
// uses-cert: stamp GOLD ED9C-C8FE-4306-53DD
TEST(AnalogGateView, AnswersTheSharedSpiHostToo)
{
    ViewRig rig;
    const platform::IPowerEpochSource& port = rig.view;
    EXPECT_FALSE(port.analogOn());
    rig.powerOn();
    rig.clock.uptime = kPowerOn + kExpectedSettle;

    EXPECT_TRUE(port.analogOn());
    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD C07E-2C96-34FD-99F5
TEST(AnalogGateView, CountsThePowerOnsOfTheGate)
{
    ViewRig rig;
    const svc::IAnalogStatus& port = rig.view;
    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first());

    rig.powerOn();

    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD 9829-7CD1-7A47-E8D6
TEST(AnalogGateView, IsSettledAfterFourWeeksWithoutAQuery)
{
    ViewRig rig;
    rig.powerOn();

    rig.clock.uptime = kPowerOn + kFourWeeks;

    EXPECT_TRUE(rig.pinsUsable());
    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}

// uses-cert: stamp GOLD EB43-5E2B-40EF-175C
TEST(AnalogGateView, IsSettledPastAWholeTurnOfA32BitCount)
{
    ViewRig rig;
    rig.powerOn();

    const auto halfSettle =
        core::Delay<core::ms>{kExpectedSettle.value() / 2};
    rig.clock.uptime = kPowerOn + kTurnOf32Bits + halfSettle;

    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}
