// uses-cert: stamp-file GOLD 5CCA-AD8D-9575-4396
/// @file
/// Test double of the pin source: it owns a fake pin for each GPIO added.
#pragma once

#include <cstdint>
#include <map>

#include "fake_gpio_pin.hpp"
#include "platform/pin_source.hpp"

namespace platform_test {

/// Pin source fake. GPIOs that were not added have no pin.
// uses-cert: stamp GOLD CE29-BBF5-24A9-9E52
class FakePinSource final : public platform::IPinSource {
public:
    /// Gives the GPIO a fake pin and returns it.
    // uses-cert: stamp GOLD 7987-A834-AF84-B80D
    FakeGpioPin& add(core::GpioNumber gpio) { return pins_[gpio]; }

    /// The pin of the GPIO, or nullptr when it was not added.
    // uses-cert: stamp GOLD A5B4-ED55-C8CC-A8E3
    [[nodiscard]] platform::IGpioPin* pin(core::GpioNumber gpio) override
    {
        const auto found = pins_.find(gpio);
        return found == pins_.end() ? nullptr : &found->second;
    }

private:
    std::map<core::GpioNumber, FakeGpioPin> pins_;
};

}  // namespace platform_test
