// uses-cert: stamp-file GOLD CD0A-A89F-3BF2-3729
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
using platform_test::kExpectedSettle;
using platform_test::kOneMs;
using platform_test::kPowerOn;
using platform_test::kRailsBoot;
using platform_test::kTestAnalogGpio;
using platform_test::kTestDigitalGpio;
using platform_test::kTestGpio;
using platform_test::kTestLateStart;
using platform_test::kTestMinTime;
using platform_test::kTestOtherGpio;
using platform_test::kTestStart;

/// A request to drive the GPIO high for one second.
// uses-cert: stamp GOLD 3F68-C03F-47AA-C77F
ProbeRequest highFor1s(std::string_view gpio)
{
    return ProbeRequest::parse({gpio, "1", "1"}).value();
}

/// A probe over a source with two pins, with the analog domain powered
/// long enough ago to be settled.
// uses-cert: stamp GOLD A174-3F6D-052A-9470
class PinProbeTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 700C-5C9A-E186-1337
    void SetUp() override { powerAnalog(kRailsBoot); }

    // uses-cert: stamp GOLD 8F16-0C18-15C1-6DC7
    void powerAnalog(core::Instant<core::ms> now)
    {
        const auto command = CommandAuthority::fromCommand(
            CommandKeyForTests::make(), CommandSource::Http);
        ASSERT_TRUE(
            power_.gate.enableAnalog(command, now).has_value());
    }

    FakePinSource source_;
    FakeGpioPin& pin_ = source_.add(kTestGpio);
    FakeGpioPin& other_ = source_.add(kTestOtherGpio);
    FakePowerDomain power_;
    PinProbe probe_{source_, power_.gate};
};

/// Starts a probe on the pin of the analog domain and leaves it held.
// uses-cert: stamp GOLD 4B46-3E59-0926-1807
class PinProbeAnalogHeldTest : public PinProbeTest {
protected:
    // uses-cert: stamp GOLD 5C11-CF2C-1D51-61BE
    void SetUp() override
    {
        PinProbeTest::SetUp();
        const auto started =
            probe_.start(highFor1s("11"), kTestStart);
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

// uses-cert: stamp GOLD 61A4-A4D9-C3D9-E7CB
TEST_F(PinProbeTest, StartDrivesTheLevel)
{
    EXPECT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin_.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD D087-C7B3-0364-0A06
TEST_F(PinProbeTest, SecondStartIsBusyAndTouchesNoPin)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    const auto second = probe_.start(highFor1s("7"), kTestStart);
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

// uses-cert: stamp GOLD B04D-4807-D944-2FFA
TEST_F(PinProbeTest, PinTheSourceLacksIsRefused)
{
    const auto result = probe_.start(highFor1s("10"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 498A-F236-29ED-452A
TEST_F(PinProbeTest, PinErrorOnStartHoldsNothing)
{
    pin_.failNext(PlatformError::Driver);
    const auto result = probe_.start(highFor1s("3"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 7A7D-9896-9084-6751
TEST_F(PinProbeTest, TickReleasesOnlyWhenTheTimeHasElapsed)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    const auto end = kTestStart + kTestMinTime;
    EXPECT_TRUE(probe_.tick(end - kOneMs).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::Output);
    EXPECT_TRUE(probe_.tick(end).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD D314-0BF5-D55C-A185
TEST_F(PinProbeTest, TickWithNothingHeldDoesNothing)
{
    EXPECT_TRUE(probe_.tick(kTestStart).has_value());
    EXPECT_TRUE(pin_.calls().empty());
}

// uses-cert: stamp GOLD 3318-7587-4498-3218
TEST_F(PinProbeTest, FailedReleaseStaysHeldAndIsRetried)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    const auto end = kTestStart + kTestMinTime;
    pin_.failNext(PlatformError::Driver);
    const auto failed = probe_.tick(end);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PlatformError::Driver);
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(end + kOneMs).has_value());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD DFFC-6B3E-1AA0-7D38
TEST_F(PinProbeTest, DurationIsMeasuredLongAfterTheBoot)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestLateStart).has_value());
    const auto end = kTestLateStart + kTestMinTime;
    EXPECT_TRUE(probe_.tick(end - kOneMs).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(end).has_value());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 50B9-C4DA-A1C8-EA3A
TEST_F(PinProbeTest, FailedDriveFloatsThePin)
{
    pin_.failNext(PlatformError::Driver);
    const auto result = probe_.start(highFor1s("3"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    const std::vector<std::string> expected{
        platform_test::kCallSetOutput, platform_test::kCallReleaseToHighZ};
    EXPECT_EQ(pin_.calls(), expected);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD A76F-2F70-5CEF-496E
TEST_F(PinProbeAnalogOffTest, AnalogPinIsRefusedWhileTheDomainIsOff)
{
    const auto result = probe_.start(highFor1s("11"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::NotPowered);
    EXPECT_TRUE(analog_.calls().empty());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD A0A0-2592-1ACE-91BC
TEST_F(PinProbeAnalogOffTest, AnalogPinIsRefusedUntilTheDomainSettles)
{
    powerAnalog(kPowerOn);
    const auto early = kPowerOn + kExpectedSettle - kOneMs;
    const auto result = probe_.start(highFor1s("11"), early);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::NotPowered);
    EXPECT_TRUE(analog_.calls().empty());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 21B2-2550-668C-2292
TEST_F(PinProbeAnalogOffTest, AnalogPinIsDrivenOnceTheDomainHasSettled)
{
    powerAnalog(kPowerOn);
    const auto settled = kPowerOn + kExpectedSettle;
    EXPECT_TRUE(probe_.start(highFor1s("11"), settled).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 4678-3563-A4DD-99B6
TEST_F(PinProbeAnalogOffTest, PinOutsideTheDomainIsDrivenWhileItIsOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    EXPECT_TRUE(probe_.start(highFor1s("37"), kTestStart).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 3227-F3DF-B9A7-81F1
TEST_F(PinProbeAnalogHeldTest, DomainOffReleasesThePinBeforeTheWindowEnds)
{
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStart + kOneMs).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 550C-26C7-0B3B-5E22
TEST_F(PinProbeAnalogHeldTest, FailedEarlyReleaseStaysHeldAndIsRetried)
{
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    analog_.failNext(PlatformError::Driver);
    const auto failed = probe_.tick(kTestStart + kOneMs);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), PlatformError::Driver);
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(kTestStart + kOneMs + kOneMs).has_value());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 4A51-82E5-AB46-E4BD
TEST_F(PinProbeTest, PinOutsideTheDomainIsHeldWhenTheDomainGoesOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    ASSERT_TRUE(probe_.start(highFor1s("37"), kTestStart).has_value());
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStart + kOneMs).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
    EXPECT_TRUE(probe_.busy());
}
