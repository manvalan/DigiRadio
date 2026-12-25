// uses-cert: stamp-file GOLD 3813-6452-F135-C5E5
/// @file
/// Host tests of the adapters that join the BT1058 to the board layer: its
/// control pins over GPIO and its view of the analog supply.

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../boot_core/fake_restart_pending.hpp"
#include "bt1058/bt_gpio_pins.hpp"
#include "bt1058/gate_analog_view.hpp"
#include "bt_instants.hpp"
#include "bt_test_constants.hpp"
#include "command_key_for_tests.hpp"
#include "fake_gpio_pin.hpp"
#include "gate_rig.hpp"
#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"

namespace {

using bt1058::AnalogState;
using bt1058::BtPin;
using bt1058::BtPinMode;
using bt1058_test::at;
using bt1058_test::kStartMs;
using platform::PlatformError;
using platform_test::FakeGpioPin;
using platform_test::kCallReleaseToHighZ;
using platform_test::kCallSetOutput;

using Calls = std::vector<std::string>;

constexpr std::uint32_t kSettledMs =
    kStartMs + platform::kAnalogSettle.value();

const platform::ExplicitCommand kCommand =
    platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Ble);

/// A clock that shows the time it is told.
// uses-cert: stamp GOLD D319-EFFA-A608-F1AC
class SetClock final : public core::IMonotonicClock {
public:
    /// The time the next reads see, in ms.
    std::uint32_t timeMs = kStartMs;

    /// The time it was told.
    // uses-cert: stamp GOLD BB94-5C99-8790-6E9F
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{timeMs}};
    }
};

/// A view that answers as told and notes when it was looked at.
// uses-cert: stamp GOLD 9EEF-9968-2A58-E767
class CountingView final : public bt1058::IBtAnalogView {
public:
    /// What the next reads answer.
    AnalogState state = AnalogState::On;

    /// Answers and notes the time of the read.
    // uses-cert: stamp GOLD 4E5C-BDC2-E1BF-9BF8
    [[nodiscard]] AnalogState analog(core::Instant<core::ms> now) const override
    {
        reads_.push_back(now);
        return state;
    }

    /// Always the first power-up.
    // uses-cert: stamp GOLD 9511-BD2C-06E8-F374
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

    /// Times of the reads so far, in order.
    // uses-cert: stamp GOLD D8C0-EA84-CABE-F4A0
    [[nodiscard]] const std::vector<core::Instant<core::ms>>& reads() const
    {
        return reads_;
    }

private:
    mutable std::vector<core::Instant<core::ms>> reads_;
};

/// The two control pins and the adapter over them.
// uses-cert: stamp GOLD D538-C3FD-7D88-38C5
struct PinsRig {
    FakeGpioPin reset;
    FakeGpioPin sysCtrl;
    CountingView view;
    SetClock clock;
    bt1058::BtGpioPins pins{reset, sysCtrl, view, clock};

    /// The fake behind the pin of the module.
    // uses-cert: stamp GOLD B742-C539-A637-6EA8
    [[nodiscard]] FakeGpioPin& driven(BtPin pin)
    {
        return pin == BtPin::Reset ? reset : sysCtrl;
    }

    /// The fake of the other pin.
    // uses-cert: stamp GOLD A317-0EB9-2787-ED14
    [[nodiscard]] FakeGpioPin& other(BtPin pin)
    {
        return pin == BtPin::Reset ? sysCtrl : reset;
    }
};

/// A gate over fake lines, and the view of it.
// uses-cert: stamp GOLD BA92-2B02-E71A-D37F
struct ViewRig {
    FakeGpioPin enable;
    platform_test::FakeAnalogPins analog;
    platform::PowerRails rails{enable};
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source),
        fakes::kNoRestart};
    bt1058::GateAnalogView view{gate};
};

/// True when no call reached any of the analog pins.
// uses-cert: stamp GOLD E714-75DB-E2E0-C419
[[nodiscard]] bool untouched(const platform_test::FakeAnalogPins& analog)
{
    return std::ranges::all_of(analog.pins, [](const FakeGpioPin& pin) {
        return pin.calls().empty();
    });
}

/// Calls that reached the analog pins so far, all pins together.
// uses-cert: stamp GOLD 6D4E-DB57-AED4-930D
[[nodiscard]] std::size_t callCount(const platform_test::FakeAnalogPins& analog)
{
    std::size_t count = 0;
    for (const FakeGpioPin& pin : analog.pins) {
        count += pin.calls().size();
    }
    return count;
}

// uses-cert: stamp GOLD 5AC0-6E83-456F-26D3
class BtGpioPinsEachPin : public ::testing::TestWithParam<BtPin> {};

}  // namespace

// uses-cert: stamp GOLD 60BF-8672-A8A9-8240
TEST(BtGpioPins, BuildingTouchesNoPin)
{
    const PinsRig rig;
    EXPECT_TRUE(rig.reset.calls().empty());
    EXPECT_TRUE(rig.sysCtrl.calls().empty());
    EXPECT_EQ(rig.pins.failures(), 0U);
    EXPECT_EQ(rig.pins.refusedDrives(), 0U);
    EXPECT_TRUE(rig.view.reads().empty());
}

// uses-cert: stamp GOLD 5278-E02D-A400-2908
TEST_P(BtGpioPinsEachPin, LowDrivesOnlyThatPinLow)
{
    PinsRig rig;
    ASSERT_TRUE(rig.driven(GetParam())
                    .setOutput(core::PinLevel::High)
                    .has_value());
    rig.pins.set(GetParam(), BtPinMode::Low);
    const Calls expected{kCallSetOutput, kCallSetOutput};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_EQ(
        rig.driven(GetParam()).outputLevel(), core::PinLevel::Low);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
}

// uses-cert: stamp GOLD 3143-E7F0-7A5B-4954
TEST_P(BtGpioPinsEachPin, HighDrivesOnlyThatPinHigh)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::High);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallSetOutput});
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(
        rig.driven(GetParam()).outputLevel(), core::PinLevel::High);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
}

// uses-cert: stamp GOLD 966D-5FE7-6E79-7D68
TEST_P(BtGpioPinsEachPin, FloatReleasesThatPinWithoutDrivingALevel)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallReleaseToHighZ});
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
}

// uses-cert: stamp GOLD 055F-E248-60A1-4154
TEST_P(BtGpioPinsEachPin, FloatAfterADrivenLevelLeavesThePinFloating)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::High);
    rig.pins.set(GetParam(), BtPinMode::Float);
    const Calls expected{kCallSetOutput, kCallReleaseToHighZ};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 819E-9DD6-6C97-25AC
TEST_P(BtGpioPinsEachPin, EveryRefusedCallIsCounted)
{
    PinsRig rig;
    std::uint32_t refused = 0;
    for (const BtPinMode mode :
         {BtPinMode::Low, BtPinMode::High, BtPinMode::Float}) {
        rig.driven(GetParam()).failNext(PlatformError::Driver);
        rig.pins.set(GetParam(), mode);
        EXPECT_EQ(rig.pins.failures(), ++refused);
    }
}

// uses-cert: stamp GOLD F9B0-34C4-F378-EEE7
TEST_P(BtGpioPinsEachPin, ACallThatWorksIsNotCounted)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::Low);
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls().size(), 2U);
    EXPECT_EQ(rig.pins.failures(), 0U);
}

// uses-cert: stamp GOLD 670B-A316-D8D5-E6DD
TEST_P(BtGpioPinsEachPin, ALevelIsReleasedWhenTheSupplyIsOff)
{
    PinsRig rig;
    rig.view.state = AnalogState::Off;
    std::uint32_t refused = 0;
    for (const BtPinMode mode : {BtPinMode::Low, BtPinMode::High}) {
        rig.pins.set(GetParam(), mode);
        EXPECT_EQ(rig.pins.refusedDrives(), ++refused);
    }
    const Calls expected{kCallReleaseToHighZ, kCallReleaseToHighZ};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
    EXPECT_EQ(rig.pins.failures(), 0U);
}

// uses-cert: stamp GOLD B5BA-0CC8-CE1E-BEBD
TEST_P(BtGpioPinsEachPin, ADrivenPinIsReleasedOnceTheSupplyGoesOff)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::High);
    rig.view.state = AnalogState::Off;
    rig.pins.set(GetParam(), BtPinMode::High);
    const Calls expected{kCallSetOutput, kCallReleaseToHighZ};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD E1A2-26A2-8D39-80D1
TEST_P(BtGpioPinsEachPin, FloatReleasesWithoutLookingAtTheSupply)
{
    PinsRig rig;
    rig.view.state = AnalogState::Off;
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallReleaseToHighZ});
    EXPECT_TRUE(rig.view.reads().empty());
    EXPECT_EQ(rig.pins.refusedDrives(), 0U);
}

// uses-cert: stamp GOLD 8232-035A-D2E2-547E
TEST_P(BtGpioPinsEachPin, TheSupplyIsReadAgainBeforeEveryLevel)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::Low);
    rig.clock.timeMs = kSettledMs;
    rig.pins.set(GetParam(), BtPinMode::High);
    rig.pins.set(GetParam(), BtPinMode::High);
    const std::vector expected{at(kStartMs), at(kSettledMs), at(kSettledMs)};
    EXPECT_EQ(rig.view.reads(), expected);
}

// uses-cert: stamp GOLD 6E0A-CBF7-5919-86C0
TEST_P(BtGpioPinsEachPin, AFailedReleaseInPlaceOfALevelIsCountedInBoth)
{
    PinsRig rig;
    rig.view.state = AnalogState::Off;
    rig.driven(GetParam()).failNext(PlatformError::Driver);
    rig.pins.set(GetParam(), BtPinMode::High);
    EXPECT_EQ(rig.pins.refusedDrives(), 1U);
    EXPECT_EQ(rig.pins.failures(), 1U);
}

INSTANTIATE_TEST_SUITE_P(Pins, BtGpioPinsEachPin,
    ::testing::Values(BtPin::Reset, BtPin::SysCtrl));

// uses-cert: stamp GOLD 4D0A-68D5-791B-7EDE
TEST(GateAnalogView, IsOffWhileTheSupplyWasNeverSwitchedOn)
{
    const ViewRig rig;
    EXPECT_EQ(rig.view.analog(at(kStartMs)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::Off);
}

// uses-cert: stamp GOLD 0BD7-E2FA-D791-9756
TEST(GateAnalogView, IsOnOnlyOnceTheSupplyHasSettled)
{
    ViewRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    EXPECT_EQ(rig.view.analog(at(kStartMs)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs - 1)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::On);
}

// uses-cert: stamp GOLD EF2B-BEB9-FE2C-0F08
TEST(GateAnalogView, IsOffAgainAfterTheSupplyIsCut)
{
    ViewRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::On);
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::Off);
}

// uses-cert: stamp GOLD 904D-178D-BE7E-B661
TEST(GateAnalogView, CountsEachRaiseOfTheSupply)
{
    ViewRig rig;
    const core::PowerEpoch never = rig.view.powerEpoch();
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    const core::PowerEpoch raised = rig.view.powerEpoch();
    EXPECT_NE(raised, never);
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kSettledMs)).has_value());
    EXPECT_EQ(rig.view.powerEpoch(), raised);
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(rig.view.powerEpoch(), raised);
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kSettledMs)).has_value());
    EXPECT_NE(rig.view.powerEpoch(), raised);
}

// uses-cert: stamp GOLD 64DC-7464-6991-6ADD
TEST(GateAnalogView, LookingSwitchesAndDrivesNothing)
{
    ViewRig rig;
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::Off);
    EXPECT_TRUE(rig.enable.calls().empty());
    EXPECT_TRUE(untouched(rig.analog));
    EXPECT_FALSE(rig.rails.analogEnabled());
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    // The gate releases the analog pins at power on; looking adds no call.
    const std::size_t madeByGate = callCount(rig.analog);
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::On);
    EXPECT_EQ(rig.enable.calls(), Calls{kCallSetOutput});
    EXPECT_EQ(callCount(rig.analog), madeByGate);
    EXPECT_TRUE(rig.rails.analogEnabled());
}
