// uses-cert: stamp-file GOLD D823-5065-4368-F00E
/// @file
/// A channel of the DAB Band III plan.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "radio/dab_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Tag of a position in the plan of channels.
// uses-cert: stamp GOLD 0E19-7DAA-7C80-9C22
struct DabChannelTag {
    using Rep = std::uint8_t;
};

/// A position in the plan, as the chip counts it: not yet checked.
using DabChannelIndex = core::Id<DabChannelTag>;

/// One channel of the plan. It can only hold an index that exists.
// uses-cert: stamp GOLD 587D-437C-E3F4-1FBC
class DabChannel {
public:
    /// Channel at index in the plan; BadArgument past the last one.
    [[nodiscard]] static RadioResult<DabChannel> fromIndex(
        std::size_t index) noexcept;

    /// Position in the plan, the chip's FREQ_INDEX.
    [[nodiscard]] DabChannelIndex index() const noexcept;

    /// Channel name, such as "5A".
    [[nodiscard]] std::string_view name() const noexcept;

    /// Centre frequency in kHz.
    [[nodiscard]] core::Frequency<core::kHz> frequency() const noexcept;

    /// Same channel.
    [[nodiscard]] constexpr bool operator==(
        const DabChannel&) const noexcept = default;

private:
    explicit DabChannel(std::uint8_t index) noexcept;

    std::uint8_t index_;
};

}  // namespace radio
