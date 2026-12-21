// uses-cert: stamp-file GOLD ACED-7B04-3769-EBB3
/// @file
/// Translation of the board driver errors into the DSP causes.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "platform/platform_error.hpp"

namespace dsp {

/// Cause to report for a failed board driver call: Timeout and NotPowered
/// keep their meaning, every other error is Spi.
[[nodiscard]] DspError toDspError(platform::PlatformError error) noexcept;

/// Outcome of a board driver command, as a DSP outcome.
[[nodiscard]] std::expected<void, DspError> toDspStatus(
    platform::PlatformStatus status) noexcept;

}  // namespace dsp
