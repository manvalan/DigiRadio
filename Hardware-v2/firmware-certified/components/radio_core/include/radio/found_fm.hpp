// uses-cert: stamp-file GOLD 543A-8607-AAAA-231A
/// @file
/// The station of the list that a measure describes.
#pragma once

#include <optional>

#include "radio/fm_signal.hpp"
#include "radio/scan_results.hpp"

namespace radio {

/// The station on the measured channel; empty when the measure is not on a
/// channel of the band.
[[nodiscard]] std::optional<FoundFm> foundOf(const FmSignal& signal) noexcept;

/// The share of the band below a frequency, from 0 to share percent.
[[nodiscard]] core::Ratio<core::percent> bandShare(
    core::Frequency<core::kHz> at, std::int32_t share) noexcept;

}  // namespace radio
