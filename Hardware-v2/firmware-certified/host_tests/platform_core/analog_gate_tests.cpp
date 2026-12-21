// uses-cert: stamp-file GOLD 3093-9111-811A-FF7C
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
using platform_test::kExpectedSettleMs;
using platform_test::kPowerOnMs;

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
// uses-cert: stamp GOLD 2579-CB0E-89FF-D077
class LoggedPin final : public IGpioPin {
public:
    // uses-cert: stamp GOLD 0AF6-40A1-E6D0-D850
    explicit LoggedPin(CallLog& log) : log_{log} {}

    // uses-cert: stamp GOLD 0CE9-4E0B-055F-8F6E
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        log_.emplace_back(kDrive);
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD 94CF-FAEC-05D7-05EA
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return pin.readLevel();
    }

    // uses-cert: stamp GOLD 801F-3A4E-AB20-0D2B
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
// uses-cert: stamp GOLD E9E9-6808-A14B-71D0
std::array<LoggedPin, sizeof...(Index)> loggedPins(
    CallLog& log, std::index_sequence<Index...> /*count*/)
{
    return {((void)Index, LoggedPin{log})...};
}

/// The pins as the gate takes them.
// uses-cert: stamp GOLD 0B5C-983D-B239-72BB
std::array<IGpioPin*, kPinCount> pointersTo(
    std::array<LoggedPin, kPinCount>& pins)
{
    std::array<IGpioPin*, kPinCount> list{};
    std::ranges::transform(
        pins, list.begin(), [](LoggedPin& pin) { return &pin; });
    return list;
}

/// The enable line, the analog pins and the gate over them.
// uses-cert: stamp GOLD D23C-C805-9EA5-B465
struct GateRig {
    CallLog log;
    LoggedPin enable{log};
    std::array<LoggedPin, kPinCount> analog{
        loggedPins(log, std::make_index_sequence<kPinCount>{})};
    std::array<IGpioPin*, kPinCount> analogPins{pointersTo(analog)};
    platform_test::ListedPinSource source{analogPins};
    PowerRails rails{enable};
    AnalogGate gate{rails, AnalogPins::fromSource(source)};
};

/// Index of an analog domain GPIO in the list the gate takes.
// uses-cert: stamp GOLD 8DF5-9FB6-F780-59DC
std::size_t slotOf(core::GpioNumber gpio)
{
    const auto found = std::ranges::find(kAnalogDomainPins, gpio);
    return static_cast<std::size_t>(found - kAnalogDomainPins.begin());
}

/// A request to drive the BT UART transmit line high for one second.
// uses-cert: stamp GOLD BA00-AEA5-8889-F13E
platform::ProbeRequest driveUartTxHigh()
{
    const std::string gpio = std::to_string(platform::kPinBtUartTx.value());
    return platform::ProbeRequest::parse({gpio, "1", "1"}).value();
}

/// The calls of one release of every analog pin.
// uses-cert: stamp GOLD 1029-21CD-1427-F0FB
CallLog releaseOfEveryPin()
{
    return CallLog(kPinCount, kRelease);
}

/// Pin source that knows one pin, under the GPIO of the BT UART transmit.
// uses-cert: stamp GOLD 1293-F18A-6513-A597
class OnePinSource final : public platform::IPinSource {
public:
    // uses-cert: stamp GOLD 79E6-32C7-9B35-E90A
    explicit OnePinSource(IGpioPin& pin) : pin_{pin} {}

    // uses-cert: stamp GOLD 672D-D2DB-E9FF-6E34
    [[nodiscard]] IGpioPin* pin(core::GpioNumber gpio) noexcept override
    {
        return gpio == platform::kPinBtUartTx ? &pin_ : nullptr;
    }

private:
    IGpioPin& pin_;
};

/// Drives every analog pin high, as a running driver would have left it.
// uses-cert: stamp GOLD 1A06-1EAC-AF8E-1345
void driveAnalogPins(GateRig& rig)
{
    for (LoggedPin& analog : rig.analog) {
        EXPECT_TRUE(analog.pin.setOutput(core::PinLevel::High).has_value());
    }
}

// uses-cert: stamp GOLD EF72-1D7A-0733-05C2
void expectAnalogPinsFloating(const GateRig& rig)
{
    for (const LoggedPin& analog : rig.analog) {
        EXPECT_EQ(analog.pin.state(), FakeGpioPin::PinState::HighZ);
    }
}

/// Makes every analog pin append the grant it sees to the list.
// uses-cert: stamp GOLD 5486-363E-D7CA-3964
void recordGrantAtRelease(
    GateRig& rig, std::vector<bool>& seen, std::uint32_t nowMs)
{
    for (LoggedPin& analog : rig.analog) {
        analog.onRelease = [&rig, &seen, nowMs] {
            seen.push_back(rig.gate.mayUseAnalogPins(nowMs));
        };
    }
}

/// Reads everything another task may read, many times over.
// uses-cert: stamp GOLD 21EA-70E3-AEA2-7379
void pollGate(const GateRig& rig)
{
    for (std::uint32_t i = 0; i < kConcurrentPolls; ++i) {
        const std::uint32_t nowMs = kPowerOnMs + i;
        (void)rig.gate.mayUseAnalogPins(nowMs);
        (void)rig.gate.analogEnabled();
        (void)rig.gate.powerCycles();
        (void)rig.gate.analogOffByOta();
    }
}

}  // namespace

// uses-cert: stamp GOLD C80A-7445-B8AB-CEE3
TEST(AnalogGate, BootSafeDrivesEnableLowAndFloatsEveryAnalogPin)
{
    GateRig rig;
    driveAnalogPins(rig);
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    EXPECT_EQ(rig.enable.pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 195E-DEAA-F043-3385
TEST(AnalogGate, BootSafeDrivesEnableBeforeReleasingAnyPin)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.bootSafe().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.insert(expected.begin(), kDrive);
    EXPECT_EQ(rig.log, expected);
}

// uses-cert: stamp GOLD 0AA0-E25B-C1B6-5EA9
TEST(AnalogGate, ShutDownReleasesThePinsBeforeCuttingPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    driveAnalogPins(rig);
    rig.log.clear();
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 6874-599B-E268-B4A0
TEST(AnalogGate, PinErrorStillReleasesTheOthersAndCutsPower)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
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

// uses-cert: stamp GOLD 7283-07B4-3865-BA20
TEST(AnalogGate, AnalogPinsAreUsableOnlyOnceTheDomainHasSettled)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(kPowerOnMs));
    EXPECT_TRUE(rig.gate.mayUseAnalogPins(settledMs));
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
}

// uses-cert: stamp GOLD 9931-8ECD-6B80-0052
TEST(AnalogGate, ShutDownFloatsAProbedPinBeforeCuttingPower)
{
    GateRig rig;
    LoggedPin& uartTx = rig.analog[slotOf(platform::kPinBtUartTx)];
    OnePinSource source{uartTx};
    platform::PinProbe probe{source, rig.gate};
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(probe.start(driveUartTxHigh(), settledMs).has_value());
    rig.log.clear();
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    EXPECT_EQ(uartTx.pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(probe.tick(settledMs + 1).has_value());
    EXPECT_FALSE(probe.busy());
}

// uses-cert: stamp GOLD CF4F-CA02-15CF-CDBD
TEST(AnalogGate, BootSafeWithAMissingPinCutsPowerAndRefuses)
{
    GateRig rig;
    driveAnalogPins(rig);
    rig.log.clear();
    rig.analogPins.front() = nullptr;
    AnalogGate gate{rig.rails, AnalogPins::fromSource(rig.source)};
    const auto result = gate.bootSafe();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.log.front(), kDrive);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    EXPECT_EQ(rig.log.size(), kPinCount);
    EXPECT_EQ(rig.analog.back().pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 8884-EE86-1E26-8EF6
TEST(AnalogGate, ShutDownWithAMissingPinStillEndsOffAndRefuses)
{
    GateRig rig;
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    driveAnalogPins(rig);
    rig.analog.front().pin.failNext(PlatformError::Busy);
    rig.analogPins[1] = nullptr;
    AnalogGate gate{rig.rails, AnalogPins::fromSource(rig.source)};
    const auto result = gate.shutDown();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.analog.back().pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD D933-8744-1C40-DF83
TEST(AnalogGate, RefusesToPowerOnWhileLockedForAnOta)
{
    GateRig rig;
    rig.gate.lockForOta();
    const auto result = rig.gate.enableAnalog(kCommand, kPowerOnMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::OtaInProgress);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_FALSE(rig.rails.analogEnabled());
}

// uses-cert: stamp GOLD C831-C1B0-6331-B88B
TEST(AnalogGate, PowersOnAgainOnceUnlocked)
{
    GateRig rig;
    rig.gate.lockForOta();
    rig.gate.unlockAfterOta();
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 6F9A-4EAF-7C7B-4BCF
TEST(AnalogGate, CountsOnlyOffToOnTransitions)
{
    GateRig rig;
    EXPECT_EQ(rig.gate.powerCycles(), kFirstEpoch);
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(rig.gate.powerCycles(), kFirstEpoch.next());
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(rig.gate.powerCycles(), kFirstEpoch.next().next());
}

// uses-cert: stamp GOLD 812E-D8D6-8BCE-A451
TEST(AnalogGate, ARefusedPowerOnIsNotCounted)
{
    GateRig rig;
    rig.gate.lockForOta();
    EXPECT_FALSE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(rig.gate.powerCycles(), kFirstEpoch);
}

// uses-cert: stamp GOLD 9EED-AD73-C506-F5EE
TEST(AnalogGate, WithdrawsThePinsBeforeReleasingTheFirstOne)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(rig.gate.mayUseAnalogPins(settledMs));
    std::vector<bool> seen;
    recordGrantAtRelease(rig, seen, settledMs);
    EXPECT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(seen, std::vector<bool>(kPinCount, false));
}

// uses-cert: stamp GOLD C8C2-423D-2FC1-657B
TEST(AnalogGate, BootSafeWithdrawsThePinsEvenIfThePowerStaysOn)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    std::vector<bool> seen;
    recordGrantAtRelease(rig, seen, settledMs);
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.bootSafe().has_value());
    EXPECT_EQ(seen, std::vector<bool>(kPinCount, false));
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
}

// uses-cert: stamp GOLD 239E-9AFA-1F2A-AD58
TEST(AnalogGate, AFailedCutKeepsThePinsWithdrawnUntilAPowerOnCommand)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.shutDown().has_value());
    EXPECT_TRUE(rig.gate.analogEnabled());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, settledMs).has_value());
    EXPECT_TRUE(rig.gate.mayUseAnalogPins(settledMs));
}

// uses-cert: stamp GOLD 9A45-853B-DE14-A9ED
TEST(AnalogGate, ARefusedPowerOnKeepsThePinsWithdrawn)
{
    GateRig rig;
    const std::uint32_t settledMs = kPowerOnMs + kExpectedSettleMs;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    rig.gate.lockForOta();
    rig.enable.pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rig.gate.shutDown().has_value());
    EXPECT_FALSE(rig.gate.enableAnalog(kCommand, settledMs).has_value());
    EXPECT_FALSE(rig.gate.mayUseAnalogPins(settledMs));
}

// uses-cert: stamp GOLD 435A-DD3B-1782-61AB
TEST(AnalogGate, PowersOnOnlyAfterReleasingEveryAnalogPin)
{
    GateRig rig;
    driveAnalogPins(rig);
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    CallLog expected = releaseOfEveryPin();
    expected.emplace_back(kDrive);
    EXPECT_EQ(rig.log, expected);
    expectAnalogPinsFloating(rig);
}

// uses-cert: stamp GOLD 4E8A-507B-D8FF-068D
TEST(AnalogGate, APinThatCannotBeReleasedKeepsThePowerOff)
{
    for (std::size_t failing = 0; failing < kPinCount; ++failing) {
        GateRig rig;
        rig.analog[failing].pin.failNext(PlatformError::Busy);
        const auto result = rig.gate.enableAnalog(kCommand, kPowerOnMs);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), PlatformError::Busy);
        EXPECT_EQ(rig.log, releaseOfEveryPin());
        EXPECT_FALSE(rig.gate.analogEnabled());
    }
}

// uses-cert: stamp GOLD 552C-F79B-4471-A61F
TEST(AnalogGate, ACommandWhileOnTouchesNoPin)
{
    GateRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    rig.log.clear();
    EXPECT_TRUE(rig.gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 5A70-C9DD-B3BD-D564
TEST(AnalogGate, SaysWhetherTheCallPoweredTheDomain)
{
    GateRig rig;
    EXPECT_EQ(rig.gate.enableAnalog(kCommand, kPowerOnMs),
              platform::PowerChange::PoweredOn);
    EXPECT_EQ(rig.gate.enableAnalog(kCommand, kPowerOnMs),
              platform::PowerChange::Unchanged);
}

// The thread sanitizer build turns a data race here into a failure.
// uses-cert: stamp GOLD BA78-82C8-A6C6-A013
TEST(AnalogGate, OtherTasksMayReadWhileTheDomainSwitches)
{
    GateRig rig;
    std::thread reader{[&rig] { pollGate(rig); }};
    for (std::uint32_t i = 0; i < kConcurrentCycles; ++i) {
        rig.gate.lockForOta();
        rig.gate.unlockAfterOta();
        EXPECT_TRUE(rig.gate.enableAnalog(kCommand, i).has_value());
        EXPECT_TRUE(rig.gate.shutDown().has_value());
    }
    reader.join();
}

// The lock query follows lock and unlock, not the state of the power.
// uses-cert: stamp GOLD CB00-9DFD-9094-8224
TEST(AnalogGate, ReportsTheOtaLockOnlyWhileLocked)
{
    GateRig rig;
    EXPECT_FALSE(rig.gate.otaLocked());
    rig.gate.lockForOta();
    EXPECT_TRUE(rig.gate.otaLocked());
    rig.gate.unlockAfterOta();
    EXPECT_FALSE(rig.gate.otaLocked());
}
