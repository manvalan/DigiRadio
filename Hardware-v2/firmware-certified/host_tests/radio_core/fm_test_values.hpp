// uses-cert: stamp-file GOLD 8BA1-CDD9-93F7-ECB2
/// @file
/// Typed values of the FM tests, from raw numbers.
#pragma once

#include <cstdint>

#include "radio/fm_frequency.hpp"

namespace radio_test {

/// A frequency in kHz.
// uses-cert: stamp GOLD CB6C-9C4C-35CC-3AC2
[[nodiscard]] constexpr core::Frequency<core::kHz> kiloHertz(
    std::uint32_t khz) noexcept
{
    return core::Frequency<core::kHz>{static_cast<std::int32_t>(khz)};
}

/// The channel at a frequency, or why there is none.
// uses-cert: stamp GOLD 4570-D560-E33C-5E29
[[nodiscard]] inline radio::RadioResult<radio::FmFrequency> fmAt(
    std::uint32_t khz) noexcept
{
    return radio::FmFrequency::make(kiloHertz(khz));
}

}  // namespace radio_test
