// uses-cert: stamp-file GOLD 9097-8FED-DAC1-03F0
/// @file
/// Host tests of the adapters that join the BT1058 to the board layer: its
/// control pins over GPIO and its view of the analog supply.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bt1058/bt_gpio_pins.hpp"
#include "bt1058/gate_analog_view.hpp"
#include "bt_test_constants.hpp"
#include "fake_gpio_pin.hpp"
#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"

namespace {

using bt1058::AnalogState;
using bt1058::BtPin;
using bt1058::BtPinMode;
using bt1058_test::kStartMs;
using platform::PlatformError;
using platform_test::FakeGpioPin;
using platform_test::kCallReleaseToHighZ;
using platform_test::kCallSetOutput;

using Calls = std::vector<std::string>;

constexpr std::uint32_t kSettledMs = kStartMs + platform::kAnalogSettleMs;

const platform::ExplicitCommand kCommand{platform::CommandSource::Ble};

/// The two control pins and the adapter over them.
// uses-cert: stamp GOLD E370-509D-9F89-608B
struct PinsRig {
    FakeGpioPin reset;
    FakeGpioPin sysCtrl;
    bt1058::BtGpioPins pins{reset, sysCtrl};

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
// uses-cert: stamp GOLD 6CE7-79B6-05CE-E2A4
struct ViewRig {
    FakeGpioPin enable;
    FakeGpioPin analogPin;
    std::array<platform::IGpioPin*, 1> analogPins{&analogPin};
    platform::PowerRails rails{enable};
    platform::AnalogGate gate{rails, analogPins};
    bt1058::GateAnalogView view{gate};
};

// uses-cert: stamp GOLD B0D3-8578-18FD-8149
class BtGpioPinsEachPin : public ::testing::TestWithParam<BtPin> {};

}  // namespace

// uses-cert: stamp GOLD 6344-8B99-F2CC-593E
TEST(BtGpioPins, BuildingTouchesNoPin)
{
    const PinsRig rig;
    EXPECT_TRUE(rig.reset.calls().empty());
    EXPECT_TRUE(rig.sysCtrl.calls().empty());
    EXPECT_EQ(rig.pins.failures(), 0U);
}

// uses-cert: stamp GOLD FB84-14B5-0DA0-423F
TEST_P(BtGpioPinsEachPin, LowDrivesOnlyThatPinLow)
{
    PinsRig rig;
    ASSERT_TRUE(rig.driven(GetParam()).setOutput(1).has_value());
    rig.pins.set(GetParam(), BtPinMode::Low);
    const Calls expected{kCallSetOutput, kCallSetOutput};
    EXPECT_EQ(rig.driven(GetParam()).calls(), expected);
    EXPECT_EQ(rig.driven(GetParam()).outputLevel(), 0);
    EXPECT_TRUE(rig.other(GetParam()).calls().empty());
}

// uses-cert: stamp GOLD 3002-BF74-7368-3863
TEST_P(BtGpioPinsEachPin, HighDrivesOnlyThatPinHigh)
{
    PinsRig rig;
    rig.pins.set(GetParam(), BtPinMode::High);
    EXPECT_EQ(rig.driven(GetParam()).calls(), Calls{kCallSetOutput});
    EXPECT_EQ(rig.driven(GetParam()).state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(rig.driven(GetParam()).outputLevel(), 1);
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

INSTANTIATE_TEST_SUITE_P(Pins, BtGpioPinsEachPin,
    ::testing::Values(BtPin::Reset, BtPin::SysCtrl));

// uses-cert: stamp GOLD 25EA-1200-3D0C-A6CF
TEST(GateAnalogView, IsOffWhileTheSupplyWasNeverSwitchedOn)
{
    const ViewRig rig;
    EXPECT_EQ(rig.view.analog(kStartMs), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::Off);
}

// uses-cert: stamp GOLD 9941-FB1A-56C9-E695
TEST(GateAnalogView, IsOnOnlyOnceTheSupplyHasSettled)
{
    ViewRig rig;
    ASSERT_TRUE(rig.rails.enableAnalog(kCommand, kStartMs).has_value());
    EXPECT_EQ(rig.view.analog(kStartMs), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(kSettledMs - 1), AnalogState::Off);
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::On);
}

// uses-cert: stamp GOLD 2FB5-0545-7DB9-EF4B
TEST(GateAnalogView, IsOffAgainAfterTheSupplyIsCut)
{
    ViewRig rig;
    ASSERT_TRUE(rig.rails.enableAnalog(kCommand, kStartMs).has_value());
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::On);
    ASSERT_TRUE(rig.gate.shutDown().has_value());
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::Off);
}

// uses-cert: stamp GOLD C2FC-A683-5FEE-13E9
TEST(GateAnalogView, LookingSwitchesAndDrivesNothing)
{
    ViewRig rig;
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::Off);
    EXPECT_TRUE(rig.enable.calls().empty());
    EXPECT_TRUE(rig.analogPin.calls().empty());
    EXPECT_FALSE(rig.rails.analogEnabled());
    ASSERT_TRUE(rig.rails.enableAnalog(kCommand, kStartMs).has_value());
    EXPECT_EQ(rig.view.analog(kSettledMs), AnalogState::On);
    EXPECT_EQ(rig.enable.calls(), Calls{kCallSetOutput});
    EXPECT_TRUE(rig.analogPin.calls().empty());
    EXPECT_TRUE(rig.rails.analogEnabled());
}
