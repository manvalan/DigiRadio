// uses-cert: stamp-file GOLD 963D-79FC-48AB-48E9
/// @file
/// Typed values of the FM tests, from raw numbers.
#pragma once

#include <cstdint>

#include "radio/fm_frequency.hpp"

namespace radio_test {

/// A frequency in kHz.
// uses-cert: stamp GOLD F18D-A0C0-F156-F67E
[[nodiscard]] constexpr core::Frequency<core::kHz> kiloHertz(
    std::uint32_t khz) noexcept
{
    return core::Frequency<core::kHz>{static_cast<std::int32_t>(khz)};
}

/// The channel at a frequency, or why there is none.
// uses-cert: stamp GOLD F728-C6A6-7572-6559
[[nodiscard]] inline radio::RadioResult<radio::FmFrequency> fmAt(
    std::uint32_t khz) noexcept
{
    return radio::FmFrequency::make(kiloHertz(khz));
}

}  // namespace radio_test
