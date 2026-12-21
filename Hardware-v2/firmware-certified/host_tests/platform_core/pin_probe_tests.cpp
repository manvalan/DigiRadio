// uses-cert: stamp-file GOLD A405-E05D-7495-5F5E
/// @file
/// Host tests of the pin probe, run through a fake pin source.

#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_pin_source.hpp"
#include "gate_rig.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"
#include "platform/pin_probe.hpp"
#include "platform/power_rails.hpp"
#include "power_test_constants.hpp"
#include "probe_test_constants.hpp"

namespace {

using platform::CommandAuthority;
using platform_test::CommandKeyForTests;
using platform::CommandSource;
using platform::PinProbe;
using platform::PlatformError;
using platform::ProbeRequest;
using platform_test::FakeGpioPin;
using platform_test::FakePinSource;
using platform_test::FakePowerDomain;
using platform_test::kExpectedSettleMs;
using platform_test::kPowerOnMs;
using platform_test::kRailsBootMs;
using platform_test::kTestAnalogGpio;
using platform_test::kTestDigitalGpio;
using platform_test::kTestGpio;
using platform_test::kTestMinMs;
using platform_test::kTestNearWrapMs;
using platform_test::kTestOtherGpio;
using platform_test::kTestStartMs;

/// A request to drive the GPIO high for one second.
// uses-cert: stamp GOLD 3F68-C03F-47AA-C77F
ProbeRequest highFor1s(std::string_view gpio)
{
    return ProbeRequest::parse({gpio, "1", "1"}).value();
}

/// A probe over a source with two pins, with the analog domain powered
/// long enough ago to be settled.
// uses-cert: stamp GOLD B28A-FB50-524E-1D6D
class PinProbeTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 7B29-9D94-DA19-4011
    void SetUp() override { powerAnalog(kRailsBootMs); }

    // uses-cert: stamp GOLD A615-AB60-1D40-CAE3
    void powerAnalog(std::uint32_t nowMs)
    {
        const auto command = CommandAuthority::fromCommand(
            CommandKeyForTests::make(), CommandSource::Http);
        ASSERT_TRUE(
            power_.gate.enableAnalog(command, nowMs).has_value());
    }

    FakePinSource source_;
    FakeGpioPin& pin_ = source_.add(kTestGpio);
    FakeGpioPin& other_ = source_.add(kTestOtherGpio);
    FakePowerDomain power_;
    PinProbe probe_{source_, power_.gate};
};

/// Starts a probe on the pin of the analog domain and leaves it held.
// uses-cert: stamp GOLD 7327-C91B-DD4E-54C4
class PinProbeAnalogHeldTest : public PinProbeTest {
protected:
    // uses-cert: stamp GOLD 248B-2BED-4CA6-6133
    void SetUp() override
    {
        PinProbeTest::SetUp();
        const auto started =
            probe_.start(highFor1s("11"), kTestStartMs);
        ASSERT_TRUE(started.has_value());
    }

    FakeGpioPin& analog_ = source_.add(kTestAnalogGpio);
};

/// The same probe with the analog domain off, and one of its pins.
// uses-cert: stamp GOLD 21FE-58DD-CE25-3090
class PinProbeAnalogOffTest : public PinProbeTest {
protected:
    // uses-cert: stamp GOLD DB92-40F1-5391-379E
    void SetUp() override {}

    FakeGpioPin& analog_ = source_.add(kTestAnalogGpio);
};

}  // namespace

// uses-cert: stamp GOLD EFD9-1094-FBAC-188A
TEST_F(PinProbeTest, StartDrivesTheLevel)
{
    EXPECT_TRUE(probe_.start(highFor1s("3"), kTestStartMs).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin_.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 177B-340F-8F83-358E
TEST_F(PinProbeTest, SecondStartIsBusyAndTouchesNoPin)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStartMs).has_value());
    const auto second = probe_.start(highFor1s("7"), kTestStartMs);
    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), PlatformError::Busy);
    EXPECT_TRUE(other_.calls().empty());
    EXPECT_EQ(pin_.calls().size(), 1U);
}

// uses-cert: stamp GOLD 3924-EC0B-A05F-D101
TEST_F(PinProbeTest, ForbiddenPinsAreNeverDriven)
{
    FakeGpioPin& enable = source_.add(platform::kPinEnableAnalog);
    FakeGpioPin& boot = source_.add(platform::kPinBootButton);
    EXPECT_FALSE(ProbeRequest::parse({"19", "1", "1"}).has_value());
    EXPECT_FALSE(ProbeRequest::parse({"61", "1", "1"}).has_value());
    EXPECT_TRUE(enable.calls().empty());
    EXPECT_TRUE(boot.calls().empty());
}

// uses-cert: stamp GOLD EBA6-52B0-4258-B434
TEST_F(PinProbeTest, PinTheSourceLacksIsRefused)
{
    const auto result = probe_.start(highFor1s("10"), kTestStartMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 44B5-600C-0CFA-1428
TEST_F(PinProbeTest, PinErrorOnStartHoldsNothing)
{
    pin_.failNext(PlatformError::Driver);
    const auto result = probe_.start(highFor1s("3"), kTestStartMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD CE57-ED1C-5157-D1B6
TEST_F(PinProbeTest, TickReleasesOnlyWhenTheTimeHasElapsed)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStartMs).has_value());
    const auto end = kTestStartMs + kTestMinMs;
    EXPECT_TRUE(probe_.tick(end - 1).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::Output);
    EXPECT_TRUE(probe_.tick(end).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD ADED-618D-F15D-A78B
TEST_F(PinProbeTest, TickWithNothingHeldDoesNothing)
{
    EXPECT_TRUE(probe_.tick(kTestStartMs).has_value());
    EXPECT_TRUE(pin_.calls().empty());
}

// uses-cert: stamp GOLD 04FC-6935-A9C6-6708
TEST_F(PinProbeTest, FailedReleaseStaysHeldAndIsRetried)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStartMs).has_value());
    const auto end = kTestStartMs + kTestMinMs;
    pin_.failNext(PlatformError::Driver);
    const auto failed = probe_.tick(end);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PlatformError::Driver);
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(end + 1).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD FEF0-E0AB-E8C6-2D77
TEST_F(PinProbeTest, DurationSurvivesTheClockWrap)
{
    // The domain is seen settled early on, as a polling task would see it;
    // unseen for half the clock range, it would read as not yet powered.
    ASSERT_TRUE(power_.gate.mayUseAnalogPins(kTestStartMs));
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestNearWrapMs).has_value());
    const auto end = kTestNearWrapMs + kTestMinMs;
    EXPECT_TRUE(probe_.tick(end - 1).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(end).has_value());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 7529-B3B5-09F5-BA68
TEST_F(PinProbeTest, FailedDriveFloatsThePin)
{
    pin_.failNext(PlatformError::Driver);
    const auto result = probe_.start(highFor1s("3"), kTestStartMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    const std::vector<std::string> expected{
        platform_test::kCallSetOutput, platform_test::kCallReleaseToHighZ};
    EXPECT_EQ(pin_.calls(), expected);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 5142-1E97-A62A-996A
TEST_F(PinProbeAnalogOffTest, AnalogPinIsRefusedWhileTheDomainIsOff)
{
    const auto result = probe_.start(highFor1s("11"), kTestStartMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::NotPowered);
    EXPECT_TRUE(analog_.calls().empty());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 331F-2A10-2861-6DF7
TEST_F(PinProbeAnalogOffTest, AnalogPinIsRefusedUntilTheDomainSettles)
{
    powerAnalog(kPowerOnMs);
    const auto early = kPowerOnMs + kExpectedSettleMs - 1;
    const auto result = probe_.start(highFor1s("11"), early);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::NotPowered);
    EXPECT_TRUE(analog_.calls().empty());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 7169-1321-E779-F9F0
TEST_F(PinProbeAnalogOffTest, AnalogPinIsDrivenOnceTheDomainHasSettled)
{
    powerAnalog(kPowerOnMs);
    const auto settled = kPowerOnMs + kExpectedSettleMs;
    EXPECT_TRUE(probe_.start(highFor1s("11"), settled).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 66CD-E8B1-11B7-0B55
TEST_F(PinProbeAnalogOffTest, PinOutsideTheDomainIsDrivenWhileItIsOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    EXPECT_TRUE(probe_.start(highFor1s("37"), kTestStartMs).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD C949-4747-4552-D2A1
TEST_F(PinProbeAnalogHeldTest, DomainOffReleasesThePinBeforeTheWindowEnds)
{
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStartMs + 1).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD F36C-D04D-57E4-98D4
TEST_F(PinProbeAnalogHeldTest, FailedEarlyReleaseStaysHeldAndIsRetried)
{
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    analog_.failNext(PlatformError::Driver);
    const auto failed = probe_.tick(kTestStartMs + 1);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PlatformError::Driver);
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(kTestStartMs + 2).has_value());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 028C-06B8-B40B-1B5F
TEST_F(PinProbeTest, PinOutsideTheDomainIsHeldWhenTheDomainGoesOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    ASSERT_TRUE(probe_.start(highFor1s("37"), kTestStartMs).has_value());
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStartMs + 1).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
    EXPECT_TRUE(probe_.busy());
}
