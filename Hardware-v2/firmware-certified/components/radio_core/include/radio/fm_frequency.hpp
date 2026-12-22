// uses-cert: stamp-file GOLD CAD3-8B5C-EF1E-B21E
/// @file
/// A frequency the FM tuner can be set to.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/fm_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// A channel of the FM band. Holding one means the frequency is valid.
// uses-cert: stamp GOLD C1D3-0106-D63B-ED58
class FmFrequency {
public:
    /// Accepts a channel of the band; BadArgument otherwise.
    [[nodiscard]] static RadioResult<FmFrequency> make(
        core::Frequency<core::kHz> frequency) noexcept;

    /// Frequency in kHz.
    [[nodiscard]] core::Frequency<core::kHz> frequency() const noexcept;

    /// Frequency in the 10 kHz units of the chip.
    [[nodiscard]] std::uint16_t chipUnits() const noexcept;

    /// Same frequency.
    [[nodiscard]] constexpr bool operator==(
        const FmFrequency&) const noexcept = default;

private:
    explicit FmFrequency(core::Frequency<core::kHz> frequency) noexcept;

    core::Frequency<core::kHz> khz_;
};

}  // namespace radio
