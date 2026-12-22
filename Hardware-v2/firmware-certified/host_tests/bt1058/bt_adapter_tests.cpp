// uses-cert: stamp-file GOLD 89E8-6B84-B952-1EE1
/// @file
/// Host tests of the adapters that join the BT1058 to the board layer: its
/// control pins over GPIO and its view of the analog supply.

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD 6F61-0CD7-47AA-63D6
class SetClock final : public core::IMonotonicClock {
public:
    /// The time the next reads see, in ms.
    std::uint32_t timeMs = kStartMs;

    /// The time it was told.
    // uses-cert: stamp GOLD ACAA-A2D3-2F6E-CE6D
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{timeMs}};
    }
};

/// A view that answers as told and notes when it was looked at.
// uses-cert: stamp GOLD 9D18-789E-BF8F-63EC
class CountingView final : public bt1058::IBtAnalogView {
public:
    /// What the next reads answer.
    AnalogState state = AnalogState::On;

    /// Answers and notes the time of the read.
    // uses-cert: stamp GOLD 84C5-969D-6E8A-4E88
    [[nodiscard]] AnalogState analog(core::Instant<core::ms> now) const override
    {
        reads_.push_back(now);
        return state;
    }

    /// Always the first power-up.
    // uses-cert: stamp GOLD 9161-A27C-E9AC-D91C
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

    /// Times of the reads so far, in order.
    // uses-cert: stamp GOLD A2A7-AFAB-627D-B9B9
    [[nodiscard]] const std::vector<core::Instant<core::ms>>& reads() const
    {
        return reads_;
    }

private:
    mutable std::vector<core::Instant<core::ms>> reads_;
};

/// The two control pins and the adapter over them.
// uses-cert: stamp GOLD 1BC5-F44D-05E2-F15C
struct PinsRig {
    FakeGpioPin reset;
    FakeGpioPin sysCtrl;
    CountingView view;
    SetClock clock;
    bt1058::BtGpioPins pins{reset, sysCtrl, view, clock};

    /// The fake behind the pin of the module.
    // uses-cert: stamp GOLD 5050-C220-774E-A98D
    [[nodiscard]] FakeGpioPin& driven(BtPin pin)
    {
        return pin == BtPin::Reset ? reset : sysCtrl;
    }

    /// The fake of the other pin.
    // uses-cert: stamp GOLD 4401-F346-5FE7-3726
    [[nodiscard]] FakeGpioPin& other(BtPin pin)
    {
        return pin == BtPin::Reset ? sysCtrl : reset;
    }
};

/// A gate over fake lines, and the view of it.
// uses-cert: stamp GOLD AB09-7DA2-BE2F-C5FE
struct ViewRig {
    FakeGpioPin enable;
    platform_test::FakeAnalogPins analog;
    platform::PowerRails rails{enable};
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source)};
    bt1058::GateAnalogView view{gate};
};

/// True when no call reached any of the analog pins.
// uses-cert: stamp GOLD EAB9-7F09-F13C-7139
[[nodiscard]] bool untouched(const platform_test::FakeAnalogPins& analog)
{
    return std::ranges::all_of(analog.pins, [](const FakeGpioPin& pin) {
        return pin.calls().empty();
    });
}

/// Calls that reached the analog pins so far, all pins together.
// uses-cert: stamp GOLD 336A-EAB1-3833-15DA
[[nodiscard]] std::size_t callCount(const platform_test::FakeAnalogPins& analog)
{
    std::size_t count = 0;
    for (const FakeGpioPin& pin : analog.pins) {
        count += pin.calls().size();
    }
    return count;
}

// uses-cert: stamp GOLD B0D3-8578-18FD-8149
class BtGpioPinsEachPin : public ::testing::TestWithParam<BtPin> {};

}  // namespace

// uses-cert: stamp GOLD 9133-26DC-30BE-B501
TEST(BtGpioPins, BuildingTouchesNoPin)
{
    const PinsRig rig;
    EXPECT_TRUE(rig.reset.calls().empty());
    EXPECT_TRUE(rig.sysCtrl.calls().empty());
    EXPECT_EQ(rig.pins.failures(), 0U);
    EXPECT_EQ(rig.pins.refusedDrives(), 0U);
    EXPECT_TRUE(rig.view.reads().empty());
}

// uses-cert: stamp GOLD 0ECD-6E5D-31F4-A0A6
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

// uses-cert: stamp GOLD D4E5-63DA-21CE-EC18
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

// uses-cert: stamp GOLD EE7D-D31F-D8F2-63B9
TEST_P(BtGpioPinsEachPin, FloatReleasesThatPinWithoutDrivingALevel)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallReleaseToHighZ});
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
}

// uses-cert: stamp GOLD B153-30B9-116B-A1AF
TEST_P(BtGpioPinsEachPin, FloatAfterADrivenLevelLeavesThePinFloating)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::High);
    rig.pins.set(GetParam(), BtPinMode::Float);
    const Calls expected{kCallSetOutput, kCallReleaseToHighZ};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 9097-0622-2D79-6B9E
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

// uses-cert: stamp GOLD 3203-97F1-7C85-F52E
TEST_P(BtGpioPinsEachPin, ACallThatWorksIsNotCounted)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::Low);
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls().size(), 2U);
    EXPECT_EQ(rig.pins.failures(), 0U);
}

// uses-cert: stamp GOLD 0D7C-DE68-08E5-1CA3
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

// uses-cert: stamp GOLD 1AFF-A151-B1CA-F03B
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

// uses-cert: stamp GOLD BE54-7102-FF0D-B79F
TEST_P(BtGpioPinsEachPin, FloatReleasesWithoutLookingAtTheSupply)
{
    PinsRig rig;
    rig.view.state = AnalogState::Off;
    rig.pins.set(GetParam(), BtPinMode::Float);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallReleaseToHighZ});
    EXPECT_TRUE(rig.view.reads().empty());
    EXPECT_EQ(rig.pins.refusedDrives(), 0U);
}

// uses-cert: stamp GOLD 1DDD-8BFB-864E-10D4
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

// uses-cert: stamp GOLD 0934-A543-4A8D-9E3C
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

// uses-cert: stamp GOLD A4AC-E720-6A6F-496C
TEST(GateAnalogView, IsOffWhileTheSupplyWasNeverSwitchedOn)
{
    const ViewRig rig;
    EXPECT_EQ(rig.view.analog(at(kStartMs)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::Off);
}

// uses-cert: stamp GOLD A642-B388-EB90-AC6F
TEST(GateAnalogView, IsOnOnlyOnceTheSupplyHasSettled)
{
    ViewRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    EXPECT_EQ(rig.view.analog(at(kStartMs)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs - 1)), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::On);
}

// uses-cert: stamp GOLD C546-C393-3BDB-1F11
TEST(GateAnalogView, IsOffAgainAfterTheSupplyIsCut)
{
    ViewRig rig;
    ASSERT_TRUE(rig.gate.enableAnalog(kCommand, at(kStartMs)).has_value());
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::On);
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(rig.view.analog(at(kSettledMs)), AnalogState::Off);
}

// uses-cert: stamp GOLD 405C-B016-2250-4909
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

// uses-cert: stamp GOLD 8A91-8C39-17EB-5272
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
