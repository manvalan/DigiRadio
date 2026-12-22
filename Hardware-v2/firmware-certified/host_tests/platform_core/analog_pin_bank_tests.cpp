// uses-cert: stamp-file GOLD ED49-CA9E-8418-D932
/// @file
/// Host tests of the pins of the analog domain.

#include <cstdint>

#include <gtest/gtest.h>

#include "platform/analog_pin_bank.hpp"
#include "platform/board_constants.hpp"

namespace {

/// A pin that only remembers its GPIO.
// uses-cert: stamp GOLD 303D-1639-BDA2-DDEB
class NumberedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 295D-C609-7D98-881C
    explicit NumberedPin(std::uint8_t gpio) noexcept : gpio_(gpio) {}

    // uses-cert: stamp GOLD FF71-1CBB-65B2-5188
    [[nodiscard]] std::uint8_t gpio() const noexcept { return gpio_; }

    // uses-cert: stamp GOLD E347-4153-2868-791A
    [[nodiscard]] platform::PlatformStatus setOutput(std::uint8_t) override
    {
        return {};
    }

    // uses-cert: stamp GOLD CC52-16BA-C4BD-756A
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override
    {
        return 0;
    }

    // uses-cert: stamp GOLD 1278-C837-DBE8-B16B
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        return {};
    }

private:
    std::uint8_t gpio_;
};

}  // namespace

/// Entry i of the list is the pin of kAnalogDomainPins[i].
// uses-cert: stamp GOLD 2F36-CCA5-6E77-8110
TEST(AnalogPinBank, TheListFollowsTheBoard)
{
    platform::AnalogPinBank<NumberedPin> bank;
    const auto list = bank.pins();
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto* pin = static_cast<NumberedPin*>(list[i]);
        EXPECT_EQ(pin->gpio(), platform::kAnalogDomainPins[i]);
    }
}

/// The pin a driver asks for is the one the gate holds.
// uses-cert: stamp GOLD BDC7-B02B-6E0D-5C6F
TEST(AnalogPinBank, ADriverGetsThePinOfTheList)
{
    platform::AnalogPinBank<NumberedPin> bank;
    NumberedPin& rstb = bank.at<platform::kPinSi4684Rstb>();
    EXPECT_EQ(rstb.gpio(), platform::kPinSi4684Rstb);
    EXPECT_NE(std::ranges::find(bank.pins(), &rstb), bank.pins().end());
}
