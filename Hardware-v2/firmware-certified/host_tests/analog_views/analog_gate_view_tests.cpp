// uses-cert: stamp-file GOLD 7602-2FA7-95EB-0214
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
// uses-cert: stamp GOLD D374-7CA2-E8B6-A965
class FakeClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 180F-AAC9-67CD-730A
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return uptime;
    }

    core::Instant<core::ms> uptime{kPowerOn};
};

/// The view over the fake power domain.
// uses-cert: stamp GOLD C3B0-96F4-138C-4BC2
struct ViewRig {
    /// Powers the domain on as a person's command would, at the clock time.
    // uses-cert: stamp GOLD B519-5D22-FE7A-9617
    void powerOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        const auto change = domain.gate.enableAnalog(command, clock.now());
        EXPECT_TRUE(change.has_value());
    }

    /// What the gate answers at the clock time.
    // uses-cert: stamp GOLD 3D78-FE51-7096-30EB
    [[nodiscard]] bool pinsUsable() const
    {
        return domain.gate.mayUseAnalogPins(clock.now());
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

// uses-cert: stamp GOLD 2F55-2FCC-DFAA-5AF7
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
// uses-cert: stamp GOLD 92E7-065C-0990-0534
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
// uses-cert: stamp GOLD B32E-ACB1-E704-16AA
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
// uses-cert: stamp GOLD D1E8-504E-76EF-AB05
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

// uses-cert: stamp GOLD 2E9B-5223-EDA0-B0AE
TEST(AnalogGateView, CountsThePowerOnsOfTheGate)
{
    ViewRig rig;
    const svc::IAnalogStatus& port = rig.view;
    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first());

    rig.powerOn();

    EXPECT_EQ(port.powerEpoch(), core::PowerEpoch::first().next());
}

// uses-cert: stamp GOLD D1BA-349A-5D63-E701
TEST(AnalogGateView, IsSettledAfterFourWeeksWithoutAQuery)
{
    ViewRig rig;
    rig.powerOn();

    rig.clock.uptime = kPowerOn + kFourWeeks;

    EXPECT_TRUE(rig.pinsUsable());
    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}

// uses-cert: stamp GOLD 47EF-CDAF-2643-52A2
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
