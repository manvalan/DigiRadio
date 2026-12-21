// uses-cert: stamp-file GOLD B017-032D-74D4-488F
/// @file
/// A channel of the DAB Band III plan.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/dab_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// One channel of the plan. It can only hold an index that exists.
// uses-cert: stamp GOLD BA4C-1797-A044-4EF2
class DabChannel {
public:
    /// Channel at index in the plan; BadArgument past the last one.
    [[nodiscard]] static RadioResult<DabChannel> fromIndex(
        std::size_t index) noexcept;

    /// Position in the plan, the chip's FREQ_INDEX.
    [[nodiscard]] std::uint8_t index() const noexcept;

private:
    explicit DabChannel(std::uint8_t index) noexcept;

    std::uint8_t index_;
};

}  // namespace radio
