// uses-cert: stamp-file GOLD EA93-9343-12D4-2082
/// @file
/// Host tests of the pins of the analog domain.

#include <gtest/gtest.h>

#include "core/gpio_number.hpp"
#include "core/pin_level.hpp"
#include "platform/analog_pin_bank.hpp"
#include "platform/board_constants.hpp"

namespace {

/// A pin that remembers its GPIO and whether it was floated.
// uses-cert: stamp GOLD 11F0-4476-1487-E185
class NumberedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 49F5-0A8E-079C-D16D
    explicit NumberedPin(core::GpioNumber gpio) noexcept : gpio_(gpio) {}

    // uses-cert: stamp GOLD 1C6E-D0E5-B295-2C7F
    [[nodiscard]] core::GpioNumber gpio() const noexcept { return gpio_; }

    // uses-cert: stamp GOLD 6FFB-10CF-0C76-D2AC
    [[nodiscard]] platform::PlatformStatus setOutput(core::PinLevel) override
    {
        return {};
    }

    // uses-cert: stamp GOLD BBE6-EA81-C9A9-7711
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return core::PinLevel::Low;
    }

    // uses-cert: stamp GOLD 0847-C62A-1013-D5AA
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        floated_ = true;
        return {};
    }

    // uses-cert: stamp GOLD 0F45-118E-9AD4-3309
    [[nodiscard]] bool floated() const noexcept { return floated_; }

private:
    core::GpioNumber gpio_;
    bool floated_ = false;
};

}  // namespace

/// The source gives for each GPIO of the domain the pin built from it.
// uses-cert: stamp GOLD 0A3E-6649-D055-4FB1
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
// uses-cert: stamp GOLD EE95-06A3-C0CD-19EF
TEST(AnalogPinBank, TheGateListHoldsEveryPinOfTheBank)
{
    platform::AnalogPinBank<NumberedPin> bank;
    ASSERT_TRUE(bank.pins().release().has_value());
    for (const auto gpio : platform::kAnalogDomainPins) {
        EXPECT_TRUE(static_cast<NumberedPin*>(bank.pin(gpio))->floated());
    }
}

/// The pin a driver asks for is the one the gate takes.
// uses-cert: stamp GOLD 3B43-264C-542C-9EB8
TEST(AnalogPinBank, ADriverGetsThePinOfTheList)
{
    platform::AnalogPinBank<NumberedPin> bank;
    NumberedPin& rstb = bank.at<platform::kPinSi4684Rstb.value()>();
    EXPECT_EQ(rstb.gpio(), platform::kPinSi4684Rstb);
    EXPECT_EQ(bank.pin(platform::kPinSi4684Rstb), &rstb);
}
