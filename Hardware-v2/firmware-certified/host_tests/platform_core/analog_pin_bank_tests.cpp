// uses-cert: stamp-file GOLD 7520-634C-731F-0160
/// @file
/// Host tests of the pins of the analog domain.

#include <gtest/gtest.h>

#include "core/gpio_number.hpp"
#include "core/pin_level.hpp"
#include "platform/analog_pin_bank.hpp"
#include "platform/board_constants.hpp"

namespace {

/// A pin that remembers its GPIO and whether it was floated.
// uses-cert: stamp GOLD 1442-1A12-401D-C574
class NumberedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 52EE-D560-0204-E5EE
    explicit NumberedPin(core::GpioNumber gpio) noexcept : gpio_(gpio) {}

    // uses-cert: stamp GOLD 7B20-9B7D-C2C1-A78A
    [[nodiscard]] core::GpioNumber gpio() const noexcept { return gpio_; }

    // uses-cert: stamp GOLD F903-07E9-CE2E-FA23
    [[nodiscard]] platform::PlatformStatus setOutput(core::PinLevel) override
    {
        return {};
    }

    // uses-cert: stamp GOLD 8EF8-A395-E8A4-41D5
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return core::PinLevel::Low;
    }

    // uses-cert: stamp GOLD 166C-814C-689A-ACEB
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        floated_ = true;
        return {};
    }

    // uses-cert: stamp GOLD 14EF-ECAF-AAF0-2778
    [[nodiscard]] bool floated() const noexcept { return floated_; }

private:
    core::GpioNumber gpio_;
    bool floated_ = false;
};

}  // namespace

/// The source gives for each GPIO of the domain the pin built from it.
// uses-cert: stamp GOLD 96D6-19C6-B46E-E463
TEST(AnalogPinBank, TheListFollowsTheBoard)
{
    platform::AnalogPinBank<NumberedPin> bank;
    for (const auto gpio : platform::kAnalogDomainPins) {
        const auto* pin = static_cast<NumberedPin*>(bank.pin(gpio));
        ASSERT_NE(pin, nullptr);
        EXPECT_EQ(pin->gpio(), gpio);
    }
    EXPECT_EQ(bank.pin(platform::kPinEnableAnalog), nullptr);
}

/// The list the gate takes floats every pin of the bank.
// uses-cert: stamp GOLD 2655-1B70-E442-1149
TEST(AnalogPinBank, TheGateListHoldsEveryPinOfTheBank)
{
    platform::AnalogPinBank<NumberedPin> bank;
    ASSERT_TRUE(bank.pins().release().has_value());
    for (const auto gpio : platform::kAnalogDomainPins) {
        EXPECT_TRUE(static_cast<NumberedPin*>(bank.pin(gpio))->floated());
    }
}

/// The pin a driver asks for is the one the gate takes.
// uses-cert: stamp GOLD F3AB-64FE-89F7-3DD4
TEST(AnalogPinBank, ADriverGetsThePinOfTheList)
{
    platform::AnalogPinBank<NumberedPin> bank;
    NumberedPin& rstb = bank.at<platform::kPinSi4684Rstb.value()>();
    EXPECT_EQ(rstb.gpio(), platform::kPinSi4684Rstb);
    EXPECT_EQ(bank.pin(platform::kPinSi4684Rstb), &rstb);
}
