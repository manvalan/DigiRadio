// uses-cert: stamp-file GOLD 5619-F7E3-C9B3-9C03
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
// uses-cert: stamp GOLD 390F-C9A4-71BE-B7BB
class ListedPinSource final : public platform::IPinSource {
public:
    /// Reads the list on every lookup.
    // uses-cert: stamp GOLD FAFC-4D75-D6A7-9F2F
    explicit ListedPinSource(const AnalogPinList& list) noexcept
        : list_{list}
    {
    }

    /// The pin listed for the GPIO, or nullptr outside the analog domain.
    // uses-cert: stamp GOLD C40D-4960-46BA-CEAE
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
