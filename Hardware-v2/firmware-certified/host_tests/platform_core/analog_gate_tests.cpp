// uses-cert: stamp-file GOLD 2091-2349-11CD-67D0
/// @file
/// Host tests of the analog gate, run through GPIO pin fakes that share one
/// log, so that the order of the calls across pins shows.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "../boot_core/fake_restart_pending.hpp"
#include "command_key_for_tests.hpp"
#include "fake_gpio_pin.hpp"
#include "listed_pin_source.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"
#include "platform/pin_probe.hpp"
#include "platform/pin_source.hpp"
#include "platform/power_rails.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::AnalogGate;
using platform::AnalogPins;
using platform::CommandAuthority;
using platform_test::CommandKeyForTests;
using platform::CommandSource;
using platform::ExplicitCommand;
using platform::IGpioPin;
using platform::kAnalogDomainPins;
using platform::PlatformError;
using platform::PowerRails;
using platform_test::FakeGpioPin;
using platform_test::kConcurrentPolls;
using platform_test::kConcurrentCycles;
using platform_test::kExpectedSettle;
using platform_test::kOneMs;
using platform_test::kPowerOn;

using CallLog = std::vector<std::string>;

constexpr char kDrive[] = "drive";
constexpr char kRelease[] = "release";
constexpr std::size_t kPinCount = kAnalogDomainPins.size();

constexpr core::PowerEpoch kFirstEpoch = core::PowerEpoch::first();

// The list the gate is built for: all the analog pins, the Bluetooth ones
// among them, and neither the enable line nor the BOOT button.
static_assert(platform::containsPin(
    kAnalogDomainPins, platform::kPinBtUartTx));
static_assert(!platform::containsPin(
    kAnalogDomainPins, platform::kPinEnableAnalog));
static_assert(!std::is_constructible_v<
    AnalogGate, PowerRails&, std::span<IGpioPin* const>>);

const ExplicitCommand kCommand =
    CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Ble);

/// Pin fake that also writes each command to a log shared with other pins.
// uses-cert: stamp GOLD 4F93-222D-B7D1-87E2
class LoggedPin final : public IGpioPin {
public:
    // uses-cert: stamp GOLD 3783-B675-5C52-BBC4
    explicit LoggedPin(CallLog& log) : log_{log} {}

    // uses-cert: stamp GOLD 69CC-57FE-FE3D-C25D
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        log_.emplace_back(kDrive);
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD 587B-0ECC-3601-3E57
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return pin.readLevel();
    }

    // uses-cert: stamp GOLD 204D-F80A-7A66-E70C
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        log_.emplace_back(kRelease);
        if (onRelease) {
            onRelease();
        }
        return pin.releaseToHighZ();
    }

    /// The pin itself, to set failures and read its state.
    FakeGpioPin pin;
    /// Runs as the pin is about to be released.
    std::function<void()> onRelease;

private:
    CallLog& log_;
};

/// One logged pin for each index of the sequence, all on the same log.
template <std::size_t... Index>
// uses-cert: stamp GOLD 13C4-E13E-B198-4553
std::array<LoggedPin, sizeof...(Index)> loggedPins(
    CallLog& log, std::index_sequence<Index...> /*count*/)
{
    return {((void)Index, LoggedPin{log})...};
}

/// The pins as the gate takes them.
// uses-cert: stamp GOLD CB24-EA0C-30B3-49B3
std::array<IGpioPin*, kPinCount> pointersTo(
    std::array<LoggedPin, kPinCount>& pins)
{
    std::array<IGpioPin*, kPinCount> list{};
    std::ranges::transform(
        pins, list.begin(), [](LoggedPin& pin) { return &pin; });
    return list;
}

/// The enable line, the analog pins and the gate over them.
// uses-cert: stamp GOLD A3BC-D45C-EE14-96EB
struct GateRig {
    CallLog log;
    LoggedPin enable{log};
    std::array<LoggedPin, kPinCount> analog{
        loggedPins(log, std::make_index_sequence<kPinCount>{})};
    std::array<IGpioPin*, kPinCount> analogPins{pointersTo(analog)};
    platform_test::ListedPinSource source{analogPins};
    PowerRails rails{enable};
    AnalogGate gate{rails, AnalogPins::fromSource(source),
                    fakes::kNoRestart};
};

/// Index of an analog domain GPIO in the list the gate takes.
// uses-cert: stamp GOLD 3277-39C3-5ED6-91CB
std::size_t slotOf(core::GpioNumber gpio)
{
    const auto found = std::ranges::find(kAnalogDomainPins, gpio);
    return static_cast<std::size_t>(found - kAnalogDomainPins.begin());
}

/// A request to drive the BT UART transmit line high for one second.
// uses-cert: stamp GOLD 3A19-AC85-82EB-1430
platform::ProbeRequest driveUartTxHigh()
{
    const std::string gpio = std::to_string(platform::kPinBtUartTx.value());
    return platform::ProbeRequest::parse({gpio, "1", "1"}).value();
}

/// The calls of one release of every analog pin.
// uses-cert: stamp GOLD 16A8-9D0E-0DCD-00AC
CallLog releaseOfEveryPin()
{
    return CallLog(kPinCount, kRelease);
}

/// Pin source that knows one pin, under the GPIO of the BT UART transmit.
// uses-cert: stamp GOLD 4456-9C65-1A41-73D9
class OnePinSource final : public platform::IPinSource {
public:
    // uses-cert: stamp GOLD 2115-6357-DD4F-671F
    explicit OnePinSource(IGpioPin& pin) : pin_{pin} {}

    // uses-cert: stamp GOLD C0D7-08AF-83B9-CD1F
    [[nodiscard]] IGpioPin* pin(core::GpioNumber gpio) noexcept override
    {
        return gpio == platform::kPinBtUartTx ? &pin_ : nullptr;
    }

private:
    IGpioPin& pin_;
};

/// Drives every analog pin high, as a running driver would have left it.
// uses-cert: stamp GOLD 2A6A-A007-85C4-2924
void driveAnalogPins(GateRig& rig)
{
    for (LoggedPin& analog : rig.analog) {
        EXPECT_TRUE(analog.pin.setOutput(core::PinLevel::High).has_value());
    }
}

// uses-cert: stamp GOLD 0E3C-5F7C-A19B-36E3
void expectAnalogPinsFloating(const GateRig& rig)
{
    for (const LoggedPin& analog : rig.analog) {
        EXPECT_EQ(analog.pin.state(), FakeGpioPin::PinState::HighZ);
    }
}

/// Makes every analog pin append the grant it sees to the list.
// uses-cert: stamp GOLD 0991-7EAA-CCCF-C5B8
void recordGrantAtRelease(
    GateRig& rig, std::vector<bool>& seen, core::Instant<core::ms> now)
{
    for (LoggedPin& analog : rig.analog) {
        analog.onRelease = [&rig, &seen, now] {
            seen.push_back(rig.gate.mayUseAnalogPins(now));
        };
    }
}

/// Reads everything another task may read, many times over.
// uses-cert: stamp GOLD 6EE3-FA7F-9356-A1C7
void pollGate(const GateRig& rig)
{
    for (std::uint32_t i = 0; i < kConcurrentPolls; ++i) {
        const auto now = kPowerOn + core::Delay<core::ms>{i};
        (void)rig.gate.mayUseAnalogPins(now);
        (void)rig.gate.analogEnabled();
        (void)rig.gate.powerEpoch();
        (void)rig.gate.analogOffByOta();
    }
}

}  // namespace

// uses-cert: stamp GOLD F49D-6E4A-470F-34B0
TEST(AnalogGate, BootSafeDrivesEnableLowAndFloatsEveryAnalogPin)
{
    GateRig rig;
    driveAnalogPins(rig);
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    EXPECT_EQ(rig.enable.pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 0732-DD86-4092-F5DA
TEST(AnalogGate, BootSafeDrivesEnableBeforeReleasingAnyPin)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.insert(expected.begin(), kDrive);
    EXPECT_EQ(rig.log, expected);
}

// uses-cert: stamp GOLD 590B-DE47-7848-5A64
TEST(AnalogGate, ShutDownReleasesThePinsBeforeCuttingPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    driveAnalogPins(rig);
    rig.log.clear();
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD DBA5-25C2-9B53-CB61
TEST(AnalogGate, PinErrorStillReleasesTheOthersAndCutsPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    driveAnalogPins(rig);
    rig.analog[0].pin.failNext(PlatformError::Busy);
    const auto result = rig.gate.shutDown();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Busy);
    EXPECT_EQ(rig.analog[1].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(rig.analog[2].pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD B4FD-3674-BCA8-2D1C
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

// uses-cert: stamp GOLD 4160-E9EC-ED54-0B3C
TEST(AnalogGate, AnalogPinsAreUsableOnlyOnceTheDomainHasSettled)
{
    GateRig rig;
    const auto settled = kPowerOn + kExpectedSettle;
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settled));
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(kPowerOn));
    EXPECT_TRUE(rig.gate.mayUseAnalogPins(settled));
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settled));
}

// uses-cert: stamp GOLD EFFB-DEB2-BC95-912E
TEST(AnalogGate, ShutDownFloatsAProbedPinBeforeCuttingPower)
{
    GateRig rig;
    LoggedPin& uartTx = rig.analog[slotOf(platform::kPinBtUartTx)];
    OnePinSource source{uartTx};
    platform::PinProbe probe{source, rig.gate};
    const auto settled = kPowerOn + kExpectedSettle;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    ASSERT_TRUE(probe.start(driveUartTxHigh(), settled).has_value());
    rig.log.clear();
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(uartTx.pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(probe.tick(settled + kOneMs).has_value());
    EXPECT_FALSE(probe.busy());
}

// uses-cert: stamp GOLD 8D0E-A6E6-8443-AFFB
TEST(AnalogGate, BootSafeWithAMissingPinCutsPowerAndRefuses)
{
    GateRig rig;
    driveAnalogPins(rig);
    rig.log.clear();
    rig.analogPins.front() = nullptr;
    AnalogGate gate{rig.rails, AnalogPins::fromSource(rig.source),
                    fakes::kNoRestart};
    const auto result = gate.bootSafe();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.log.front(), kDrive);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    EXPECT_EQ(rig.log.size(), kPinCount);
    EXPECT_EQ(rig.analog.back().pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD FDBB-B142-FCEE-F321
TEST(AnalogGate, ShutDownWithAMissingPinStillEndsOffAndRefuses)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    driveAnalogPins(rig);
    rig.analog.front().pin.failNext(PlatformError::Busy);
    rig.analogPins[1] = nullptr;
    AnalogGate gate{rig.rails, AnalogPins::fromSource(rig.source),
                    fakes::kNoRestart};
    const auto result = gate.shutDown();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.analog.back().pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD C9FE-FA8E-2774-AD2F
TEST(AnalogGate, RefusesToPowerOnWhileLockedForAnOta)
{
    GateRig rig;
    rig.gate.lockForOta();
    const auto result = rig.gate.enableAnalog(kCommand, kPowerOn);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::OtaInProgress);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD EF63-3337-804B-BB32
TEST(AnalogGate, PowersOnAgainOnceUnlocked)
{
    GateRig rig;
    rig.gate.lockForOta();
    rig.gate.unlockAfterOta();
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 2EF5-F915-0851-A55E
TEST(AnalogGate, CountsOnlyOffToOnTransitions)
{
    GateRig rig;
    EXPECT_EQ(rig.gate.powerEpoch(), kFirstEpoch);
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(rig.gate.powerEpoch(), kFirstEpoch.next());
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(rig.gate.powerEpoch(), kFirstEpoch.next().next());
}

// uses-cert: stamp GOLD B7D4-2942-87E0-C295
TEST(AnalogGate, ARefusedPowerOnIsNotCounted)
{
    GateRig rig;
    rig.gate.lockForOta();
    EXPECT_FALSE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(rig.gate.powerEpoch(), kFirstEpoch);
}

// uses-cert: stamp GOLD 9AEE-7157-E723-92A4
TEST(AnalogGate, WithdrawsThePinsBeforeReleasingTheFirstOne)
{
    GateRig rig;
    const auto settled = kPowerOn + kExpectedSettle;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    ASSERT_TRUE(rig.gate.mayUseAnalogPins(settled));
    std::vector<bool> seen;
    recordGrantAtRelease(rig, seen, settled);
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(seen, std::vector<bool>(kPinCount, false));
}

// uses-cert: stamp GOLD 3313-1798-2A4A-4E05
TEST(AnalogGate, BootSafeWithdrawsThePinsEvenIfThePowerStaysOn)
{
    GateRig rig;
    const auto settled = kPowerOn + kExpectedSettle;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    std::vector<bool> seen;
    recordGrantAtRelease(rig, seen, settled);
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.bootSafe().has_value());
    EXPECT_EQ(seen, std::vector<bool>(kPinCount, false));
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settled));
}

// uses-cert: stamp GOLD F80E-B14E-42E4-BF04
TEST(AnalogGate, AFailedCutKeepsThePinsWithdrawnUntilAPowerOnCommand)
{
    GateRig rig;
    const auto settled = kPowerOn + kExpectedSettle;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.shutDown().has_value());
    EXPECT_TRUE(rig.gate.analogEnabled());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settled));
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, settled).has_value());
    EXPECT_TRUE(rig.gate.mayUseAnalogPins(settled));
}

// uses-cert: stamp GOLD DBEB-1AC1-C93F-42A0
TEST(AnalogGate, ARefusedPowerOnKeepsThePinsWithdrawn)
{
    GateRig rig;
    const auto settled = kPowerOn + kExpectedSettle;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    rig.gate.lockForOta();
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.shutDown().has_value());
    EXPECT_FALSE(rig.gate.enableAnalog(kCommand, settled).has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settled));
}

// uses-cert: stamp GOLD FA5E-8225-5365-B82E
TEST(AnalogGate, PowersOnOnlyAfterReleasingEveryAnalogPin)
{
    GateRig rig;
    driveAnalogPins(rig);
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 936C-36E0-3E49-218F
TEST(AnalogGate, APinThatCannotBeReleasedKeepsThePowerOff)
{
    for (std::size_t failing = 0; failing < kPinCount; ++failing) {
        GateRig rig;
        rig.analog[failing].pin.failNext(PlatformError::Busy);
        const auto result = rig.gate.enableAnalog(kCommand, kPowerOn);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), PlatformError::Busy);
        EXPECT_EQ(rig.log, releaseOfEveryPin());
        EXPECT_FALSE(rig.gate.analogEnabled());
    }
}

// uses-cert: stamp GOLD B56A-7966-F708-7499
TEST(AnalogGate, ACommandWhileOnTouchesNoPin)
{
    GateRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    rig.log.clear();
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 19E9-0D9A-51C1-2B9C
TEST(AnalogGate, SaysWhetherTheCallPoweredTheDomain)
{
    GateRig rig;
    EXPECT_EQ(rig.gate.enableAnalog(kCommand, kPowerOn),
              platform::PowerChange::PoweredOn);
    EXPECT_EQ(rig.gate.enableAnalog(kCommand, kPowerOn),
              platform::PowerChange::Unchanged);
}

// The thread sanitizer build turns a data race here into a failure.
// uses-cert: stamp GOLD FE18-D95D-6344-EA3A
TEST(AnalogGate, OtherTasksMayReadWhileTheDomainSwitches)
{
    GateRig rig;
    std::thread reader{[&rig] { pollGate(rig); }};
    for (std::uint32_t i = 0; i < kConcurrentCycles; ++i) {
        rig.gate.lockForOta();
        rig.gate.unlockAfterOta();
        EXPECT_TRUE(rig.gate.enableAnalog(
            kCommand, kPowerOn + core::Delay<core::ms>{i}).has_value());
        EXPECT_TRUE(rig.gate.shutDown().has_value());
    }
    reader.join();
}

// The lock query follows lock and unlock, not the state of the power.
// uses-cert: stamp GOLD 2F1A-14CE-EF7E-091A
TEST(AnalogGate, ReportsTheOtaLockOnlyWhileLocked)
{
    GateRig rig;
    EXPECT_FALSE(rig.gate.otaLocked());
    rig.gate.lockForOta();
    EXPECT_TRUE(rig.gate.otaLocked());
    rig.gate.unlockAfterOta();
    EXPECT_FALSE(rig.gate.otaLocked());
}
