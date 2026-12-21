// uses-cert: stamp-file GOLD 545C-3F78-1DCD-C442
/// @file
/// Host tests of the analog gate, run through GPIO pin fakes that share one
/// log, so that the order of the calls across pins shows.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/pin_probe.hpp"
#include "platform/pin_source.hpp"
#include "platform/power_rails.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::AnalogGate;
using platform::CommandSource;
using platform::ExplicitCommand;
using platform::IGpioPin;
using platform::PlatformError;
using platform::PowerRails;
using platform_test::FakeGpioPin;
using platform_test::kExpectedSettleMs;
using platform_test::kGatePinCount;
using platform_test::kPowerOnMs;

using CallLog = std::vector<std::string>;

constexpr char kDrive[] = "drive";
constexpr char kRelease[] = "release";

const ExplicitCommand kCommand{CommandSource::Ble};

/// Pin fake that also writes each command to a log shared with other pins.
// uses-cert: stamp GOLD 204A-3259-305A-DCDF
class LoggedPin final : public IGpioPin {
public:
    // uses-cert: stamp GOLD 0AF6-40A1-E6D0-D850
    explicit LoggedPin(CallLog& log) : log_{log} {}

    // uses-cert: stamp GOLD 8B23-BAE6-A12C-EA5C
    [[nodiscard]] platform::PlatformStatus setOutput(
        std::uint8_t level) override
    {
        log_.emplace_back(kDrive);
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD 4D51-6F77-B500-C11F
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override
    {
        return pin.readLevel();
    }

    // uses-cert: stamp GOLD AEC4-CE9D-D415-0079
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        log_.emplace_back(kRelease);
        return pin.releaseToHighZ();
    }

    /// The pin itself, to set failures and read its state.
    FakeGpioPin pin;

private:
    CallLog& log_;
};

/// The enable line, the analog pins and the gate over them.
// uses-cert: stamp GOLD 1996-38CB-CFA4-C989
struct GateRig {
    CallLog log;
    LoggedPin enable{log};
    std::array<LoggedPin, kGatePinCount> analog{
        LoggedPin{log}, LoggedPin{log}, LoggedPin{log}};
    std::array<IGpioPin*, kGatePinCount> analogPins{
        &analog[0], &analog[1], &analog[2]};
    PowerRails rails{enable};
    AnalogGate gate{rails, analogPins};
};

/// Pin source that knows one pin, under the GPIO of the BT UART transmit.
// uses-cert: stamp GOLD 6989-2D1B-955D-0E2F
class OnePinSource final : public platform::IPinSource {
public:
    // uses-cert: stamp GOLD 79E6-32C7-9B35-E90A
    explicit OnePinSource(IGpioPin& pin) : pin_{pin} {}

    // uses-cert: stamp GOLD 2FBB-3E5B-C44F-4D75
    [[nodiscard]] IGpioPin* pin(std::uint8_t gpio) noexcept override
    {
        return gpio == platform::kPinBtUartTx ? &pin_ : nullptr;
    }

private:
    IGpioPin& pin_;
};

/// Drives every analog pin high, as a running driver would have left it.
// uses-cert: stamp GOLD C32B-8576-25B7-1522
void driveAnalogPins(GateRig& rig)
{
    for (LoggedPin& analog : rig.analog) {
        EXPECT_TRUE(analog.pin.setOutput(1).has_value());
    }
}

// uses-cert: stamp GOLD EF72-1D7A-0733-05C2
void expectAnalogPinsFloating(const GateRig& rig)
{
    for (const LoggedPin& analog : rig.analog) {
        EXPECT_EQ(analog.pin.state(), FakeGpioPin::PinState::HighZ);
    }
}

}  // namespace

// uses-cert: stamp GOLD 764E-3B2E-539C-F776
TEST(AnalogGate, BootSafeDrivesEnableLowAndFloatsEveryAnalogPin)
{
    GateRig rig;
    driveAnalogPins(rig);
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    EXPECT_EQ(rig.enable.pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.enable.pin.outputLevel(), 0);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 3846-48EE-C4EE-4B7F
TEST(AnalogGate, BootSafeDrivesEnableBeforeReleasingAnyPin)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    const CallLog expected{kDrive, kRelease, kRelease, kRelease};
    EXPECT_EQ(rig.log, expected);
}

// uses-cert: stamp GOLD A67B-9063-CFD6-8A00
TEST(AnalogGate, ShutDownReleasesThePinsBeforeCuttingPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    driveAnalogPins(rig);
    rig.log.clear();
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    const CallLog expected{kRelease, kRelease, kRelease, kDrive};
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(rig.enable.pin.outputLevel(), 0);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD B446-D513-0DB0-78F4
TEST(AnalogGate, PinErrorStillReleasesTheOthersAndCutsPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    driveAnalogPins(rig);
    rig.analog[0].pin.failNext(PlatformError::Busy);
    const auto result = rig.gate.shutDown();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Busy);
    EXPECT_EQ(rig.analog[1].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(rig.analog[2].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD C702-9FDE-9DA1-6ED9
TEST(AnalogGate, BootSafeReportsTheEnableErrorAndStillReleases)
{
    GateRig rig;
    driveAnalogPins(rig);
    rig.enable.pin.failNext(PlatformError::Driver);
    rig.analog[0].pin.failNext(PlatformError::Busy);
    const auto result = rig.gate.bootSafe();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_EQ(rig.analog[1].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(rig.analog[2].pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 9BBE-1ED7-4293-BFE4
TEST(AnalogGate, AnalogPinsAreUsableOnlyOnceTheDomainHasSettled)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
    EXPECT_TRUE(rig.rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(kPowerOnMs));
    EXPECT_TRUE(rig.gate.mayUseAnalogPins(settledMs));
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
}

// uses-cert: stamp GOLD F901-DCED-F027-5D57
TEST(AnalogGate, ShutDownFloatsAProbedPinBeforeCuttingPower)
{
    GateRig rig;
    OnePinSource source{rig.analog[1]};
    platform::PinProbe probe{source, rig.gate};
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    const std::string gpio = std::to_string(platform::kPinBtUartTx);
    const auto request = platform::ProbeRequest::parse({gpio, "1", "1"});
    ASSERT_TRUE(probe.start(request.value(), settledMs).has_value());
    rig.log.clear();
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    const CallLog expected{kRelease, kRelease, kRelease, kDrive};
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(rig.analog[1].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(probe.tick(settledMs + 1).has_value());
    EXPECT_FALSE(probe.busy());
}
