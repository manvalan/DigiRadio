// uses-cert: stamp-file GOLD 1D39-04F8-90ED-B8A5
/// @file
/// Rules that decide whether a register read proves anything.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Result of reading one 16-bit register.
using RegisterRead = std::expected<std::uint16_t, DspError>;

/// Refuses the values of a silent chip (0x0000 and 0xFFFF). A bus error is
/// passed on with its own cause.
[[nodiscard]] RegisterRead healthyRead(const RegisterRead& raw);

/// Passes only when PLL_CTRL0 was really read and holds the locked value.
[[nodiscard]] std::expected<void, DspError> verifyPllLocked(
    const RegisterRead& raw);

/// Passes only when the core status was really read and says "running".
[[nodiscard]] std::expected<void, DspError> verifyCoreRunning(
    const RegisterRead& raw);

}  // namespace dsp
