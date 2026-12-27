// uses-cert: stamp-file GOLD 41F2-907B-E82E-DE4F
/// @file
/// Test double of the pin source: it owns a fake pin for each GPIO added.
#pragma once

#include <cstdint>
#include <map>

#include "fake_gpio_pin.hpp"
#include "platform/pin_source.hpp"

namespace platform_test {

/// Pin source fake. GPIOs that were not added have no pin.
// uses-cert: stamp GOLD 78FB-22B1-1F32-2483
class FakePinSource final : public platform::IPinSource {
public:
    /// Gives the GPIO a fake pin and returns it.
    // uses-cert: stamp GOLD 7987-A834-AF84-B80D
    FakeGpioPin& add(core::GpioNumber gpio) { return pins_[gpio]; }

    /// The fake pin of a GPIO already added, to look at what was done.
    // uses-cert: stamp GOLD E526-6013-7A7C-320C
    [[nodiscard]] const FakeGpioPin& added(core::GpioNumber gpio) const
    {
        return pins_.at(gpio);
    }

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
