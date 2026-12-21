// uses-cert: stamp-file GOLD A31E-A8FE-A635-A36F
/// @file
/// Test double of the pin source: it owns a fake pin for each GPIO added.
#pragma once

#include <cstdint>
#include <map>

#include "fake_gpio_pin.hpp"
#include "platform/pin_source.hpp"

namespace platform_test {

/// Pin source fake. GPIOs that were not added have no pin.
// uses-cert: stamp GOLD 9DA7-6ED2-674B-56CB
class FakePinSource final : public platform::IPinSource {
public:
    /// Gives the GPIO a fake pin and returns it.
    // uses-cert: stamp GOLD F64C-DFD3-5A29-8C65
    FakeGpioPin& add(std::uint8_t gpio) { return pins_[gpio]; }

    /// The pin of the GPIO, or nullptr when it was not added.
    // uses-cert: stamp GOLD 77A2-4051-D4AD-77D7
    [[nodiscard]] platform::IGpioPin* pin(std::uint8_t gpio) override
    {
        const auto found = pins_.find(gpio);
        return found == pins_.end() ? nullptr : &found->second;
    }

private:
    std::map<std::uint8_t, FakeGpioPin> pins_;
};

}  // namespace platform_test
