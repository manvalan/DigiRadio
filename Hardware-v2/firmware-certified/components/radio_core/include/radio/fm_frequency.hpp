// uses-cert: stamp-file GOLD 4BAB-DA74-60AE-48B3
/// @file
/// A frequency the FM tuner can be set to.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/fm_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// A channel of the FM band. Holding one means the frequency is valid.
// uses-cert: stamp GOLD 9525-6AF6-EAB7-58E0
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
