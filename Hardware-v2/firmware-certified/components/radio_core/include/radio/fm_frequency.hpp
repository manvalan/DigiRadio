// uses-cert: stamp-file GOLD 27C4-5649-7ED0-5486
/// @file
/// A frequency the FM tuner can be set to.
#pragma once

#include <cstdint>

#include "radio/fm_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// A channel of the FM band. Holding one means the frequency is valid.
// uses-cert: stamp GOLD 86AE-A0F1-6C76-C960
class FmFrequency {
public:
    /// Accepts a channel of the band; BadArgument otherwise.
    [[nodiscard]] static RadioResult<FmFrequency> fromKHz(
        std::uint32_t khz) noexcept;

    /// Frequency in kHz.
    [[nodiscard]] std::uint32_t kHz() const noexcept;

    /// Frequency in the 10 kHz units of the chip.
    [[nodiscard]] std::uint16_t chipUnits() const noexcept;

private:
    explicit FmFrequency(std::uint32_t khz) noexcept;

    std::uint32_t khz_;
};

}  // namespace radio
