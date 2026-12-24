// uses-cert: stamp-file GOLD 2367-6EB5-1C1E-5F9E
/// @file
/// Pin source over a list of pins in the order of the analog domain.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "platform/board_constants.hpp"
#include "platform/pin_source.hpp"

namespace platform_test {

/// One entry for each GPIO of kAnalogDomainPins.
using AnalogPinList = std::array<
    platform::IGpioPin*, platform::kAnalogDomainPins.size()>;

/// Hands out the listed pins by the GPIO of their slot. The list outlives
/// the source and may change until the pins are taken from it.
// uses-cert: stamp GOLD 5426-FB6A-C1C8-121A
class ListedPinSource final : public platform::IPinSource {
public:
    /// Reads the list on every lookup.
    // uses-cert: stamp GOLD A29D-5200-3C6B-52AA
    explicit ListedPinSource(const AnalogPinList& list) noexcept
        : list_{list}
    {
    }

    /// The pin listed for the GPIO, or nullptr outside the analog domain.
    // uses-cert: stamp GOLD 0135-6615-2027-D436
    [[nodiscard]] platform::IGpioPin* pin(core::GpioNumber gpio) override
    {
        const auto found =
            std::ranges::find(platform::kAnalogDomainPins, gpio);
        return found == platform::kAnalogDomainPins.end()
            ? nullptr
            : list_[static_cast<std::size_t>(
                  found - platform::kAnalogDomainPins.begin())];
    }

private:
    const AnalogPinList& list_;
};

}  // namespace platform_test
