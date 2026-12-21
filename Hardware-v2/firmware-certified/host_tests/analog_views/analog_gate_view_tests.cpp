// uses-cert: stamp-file GOLD FD94-B59B-C153-E76E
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
// uses-cert: stamp GOLD 718D-9CAA-EB3C-D1E2
class FakeClock final : public boot::IClock {
public:
    // uses-cert: stamp GOLD 181D-73B5-4287-DB84
    [[nodiscard]] std::uint32_t nowMs() const override { return now; }

    std::uint32_t now{kPowerOnMs};
};

/// The view over the fake power domain.
// uses-cert: stamp GOLD 1F60-A501-64EF-59FC
struct ViewRig {
    /// Powers the domain on as a person's command would, at the clock time.
    // uses-cert: stamp GOLD D149-9203-849B-F504
    void powerOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        EXPECT_TRUE(domain.gate.enableAnalog(command, clock.now).has_value());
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

// uses-cert: stamp GOLD 3363-0FDA-F0AE-43D2
TEST(AnalogGateView, IsOnOnlyOnceTheDomainHasSettled)
{
    ViewRig rig;
    rig.powerOn();
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());

    rig.clock.now = kPowerOnMs + kExpectedSettleMs;

    EXPECT_TRUE(rig.services());
    EXPECT_TRUE(rig.processor());
}

// A failed cut leaves the rail on, as it is in the middle of a shutdown.
// uses-cert: stamp GOLD ED84-B501-0FD4-634F
TEST(AnalogGateView, IsOffAsSoonAsThePinsAreWithdrawn)
{
    ViewRig rig;
    rig.powerOn();
    rig.clock.now = kPowerOnMs + kExpectedSettleMs;
    rig.domain.enable.failNext(platform::PlatformError::Driver);

    ASSERT_FALSE(rig.domain.gate.shutDown().has_value());

    EXPECT_TRUE(rig.domain.gate.analogEnabled());
    EXPECT_FALSE(rig.services());
    EXPECT_FALSE(rig.processor());
}
