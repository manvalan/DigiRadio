// uses-cert: stamp-file GOLD 03D3-1BFC-2A01-689A
/// @file
/// Test double of the pin source: it owns a fake pin for each GPIO added.
#pragma once

#include <cstdint>
#include <map>

#include "fake_gpio_pin.hpp"
#include "platform/pin_source.hpp"

namespace platform_test {

/// Pin source fake. GPIOs that were not added have no pin.
// uses-cert: stamp GOLD 7BE5-A72D-31ED-63E0
class FakePinSource final : public platform::IPinSource {
public:
    /// Gives the GPIO a fake pin and returns it.
    // uses-cert: stamp GOLD 3A89-4C15-E10A-A140
    FakeGpioPin& add(core::GpioNumber gpio) { return pins_[gpio]; }

    /// The pin of the GPIO, or nullptr when it was not added.
    // uses-cert: stamp GOLD 658E-CC8E-A870-65B5
    [[nodiscard]] platform::IGpioPin* pin(core::GpioNumber gpio) override
    {
        const auto found = pins_.find(gpio);
        return found == pins_.end() ? nullptr : &found->second;
    }

private:
    std::map<core::GpioNumber, FakeGpioPin> pins_;
};

}  // namespace platform_test
