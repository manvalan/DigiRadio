// uses-cert: stamp-file GOLD DF95-3B39-3777-5C13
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
// uses-cert: stamp GOLD 59DF-AFCF-1829-B415
ProbeRequest highFor1s(std::string_view gpio)
{
    return ProbeRequest::parse({gpio, "1", "1"}).value();
}

/// A probe over a source with two pins, with the analog domain powered
/// long enough ago to be settled.
// uses-cert: stamp GOLD C892-8386-C6EF-7DCA
class PinProbeTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD A5FB-620A-580D-E24E
    void SetUp() override { powerAnalog(kRailsBoot); }

    // uses-cert: stamp GOLD 45D1-0901-08F0-8051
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
// uses-cert: stamp GOLD E0EC-C158-CA14-082A
class PinProbeAnalogHeldTest : public PinProbeTest {
protected:
    // uses-cert: stamp GOLD 5998-3B1D-0E61-D024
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
// uses-cert: stamp GOLD F4E7-56AE-0128-B8FC
class PinProbeAnalogOffTest : public PinProbeTest {
protected:
    // uses-cert: stamp GOLD 05BB-030B-E811-4FA8
    void SetUp() override {}

    FakeGpioPin& analog_ = source_.add(kTestAnalogGpio);
};

}  // namespace

// uses-cert: stamp GOLD C01D-0A8C-8682-46BB
TEST_F(PinProbeTest, StartDrivesTheLevel)
{
    EXPECT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_EQ(pin_.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin_.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 6C9B-386D-128F-4642
TEST_F(PinProbeTest, SecondStartIsBusyAndTouchesNoPin)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestStart).has_value());
    const auto second = probe_.start(highFor1s("7"), kTestStart);
    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), PlatformError::Busy);
    EXPECT_TRUE(other_.calls().empty());
    EXPECT_EQ(pin_.calls().size(), 1U);
}

// uses-cert: stamp GOLD 2524-4F0E-399D-F0EE
TEST_F(PinProbeTest, ForbiddenPinsAreNeverDriven)
{
    FakeGpioPin& enable = source_.add(platform::kPinEnableAnalog);
    FakeGpioPin& boot = source_.add(platform::kPinBootButton);
    EXPECT_FALSE(ProbeRequest::parse({"19", "1", "1"}).has_value());
    EXPECT_FALSE(ProbeRequest::parse({"61", "1", "1"}).has_value());
    EXPECT_TRUE(enable.calls().empty());
    EXPECT_TRUE(boot.calls().empty());
}

// uses-cert: stamp GOLD 57CB-C1F5-514E-4370
TEST_F(PinProbeTest, PinTheSourceLacksIsRefused)
{
    const auto result = probe_.start(highFor1s("10"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 4432-472C-E3FE-0E0C
TEST_F(PinProbeTest, PinErrorOnStartHoldsNothing)
{
    pin_.failNext(PlatformError::Driver);
    const auto result = probe_.start(highFor1s("3"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 008C-E84E-2F78-6710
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

// uses-cert: stamp GOLD 60A1-1F13-8453-C63D
TEST_F(PinProbeTest, TickWithNothingHeldDoesNothing)
{
    EXPECT_TRUE(probe_.tick(kTestStart).has_value());
    EXPECT_TRUE(pin_.calls().empty());
}

// uses-cert: stamp GOLD 0150-4087-8E39-EF62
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

// uses-cert: stamp GOLD D8AC-2D58-F92A-FD2D
TEST_F(PinProbeTest, DurationIsMeasuredLongAfterTheBoot)
{
    ASSERT_TRUE(probe_.start(highFor1s("3"), kTestLateStart).has_value());
    const auto end = kTestLateStart + kTestMinTime;
    EXPECT_TRUE(probe_.tick(end - kOneMs).has_value());
    EXPECT_TRUE(probe_.busy());
    EXPECT_TRUE(probe_.tick(end).has_value());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD E058-3CED-38A5-5D76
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

// uses-cert: stamp GOLD D1F9-CF5E-3CC3-0EB1
TEST_F(PinProbeAnalogOffTest, AnalogPinIsRefusedWhileTheDomainIsOff)
{
    const auto result = probe_.start(highFor1s("11"), kTestStart);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::NotPowered);
    EXPECT_TRUE(analog_.calls().empty());
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD A626-07F4-3E5F-3355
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

// uses-cert: stamp GOLD 5D91-95BE-10FE-8DFD
TEST_F(PinProbeAnalogOffTest, AnalogPinIsDrivenOnceTheDomainHasSettled)
{
    powerAnalog(kPowerOn);
    const auto settled = kPowerOn + kExpectedSettle;
    EXPECT_TRUE(probe_.start(highFor1s("11"), settled).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD A7C5-AE47-9D1D-8CFD
TEST_F(PinProbeAnalogOffTest, PinOutsideTheDomainIsDrivenWhileItIsOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    EXPECT_TRUE(probe_.start(highFor1s("37"), kTestStart).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 7B7A-E4A6-7A51-CE72
TEST_F(PinProbeAnalogHeldTest, DomainOffReleasesThePinBeforeTheWindowEnds)
{
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStart + kOneMs).has_value());
    EXPECT_EQ(analog_.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(probe_.busy());
}

// uses-cert: stamp GOLD 8DA7-A7AA-CA76-E0C1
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

// uses-cert: stamp GOLD C092-7426-8CE6-732A
TEST_F(PinProbeTest, PinOutsideTheDomainIsHeldWhenTheDomainGoesOff)
{
    FakeGpioPin& digital = source_.add(kTestDigitalGpio);
    ASSERT_TRUE(probe_.start(highFor1s("37"), kTestStart).has_value());
    ASSERT_TRUE(power_.gate.shutDown().has_value());
    EXPECT_TRUE(probe_.tick(kTestStart + kOneMs).has_value());
    EXPECT_EQ(digital.state(), FakeGpioPin::PinState::Output);
    EXPECT_TRUE(probe_.busy());
}
