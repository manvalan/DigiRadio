// uses-cert: stamp-file GOLD DEC6-D728-2B68-AFD3
/// @file
/// A channel of the DAB Band III plan.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "radio/dab_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// One channel of the plan. It can only hold an index that exists.
// uses-cert: stamp GOLD 5B1F-94AB-C42F-5FBF
class DabChannel {
public:
    /// Channel at index in the plan; BadArgument past the last one.
    [[nodiscard]] static RadioResult<DabChannel> fromIndex(
        std::size_t index) noexcept;

    /// Position in the plan, the chip's FREQ_INDEX.
    [[nodiscard]] std::uint8_t index() const noexcept;

    /// Channel name, such as "5A".
    [[nodiscard]] std::string_view name() const noexcept;

    /// Centre frequency in kHz.
    [[nodiscard]] std::uint32_t kilohertz() const noexcept;

private:
    explicit DabChannel(std::uint8_t index) noexcept;

    std::uint8_t index_;
};

}  // namespace radio
