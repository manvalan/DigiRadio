// uses-cert: stamp-file GOLD A2A9-A26F-CF4B-81FF
/// @file
/// Rules that decide whether a register read proves anything.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Result of reading one 16-bit register.
using RegisterRead = std::expected<std::uint16_t, DspError>;

/// Refuses the values of a silent chip (0x0000 and 0xFFFF). A bus error is
/// passed on with its own cause.
[[nodiscard]] RegisterRead healthyRead(const RegisterRead& raw);

/// Passes only when PLL_LOCK (0xF004) was really read and is exactly 0x0001.
/// 0x0000 is "not locked"; 0xFFFF and any value with reserved bits set are
/// unhealthy reads.
[[nodiscard]] std::expected<void, DspError> verifyPllLocked(
    const RegisterRead& raw);

/// True when the state bits of a CORE_STATUS word are those of a running
/// core: see kCoreStateMask.
[[nodiscard]] bool isRunningState(CoreStatusWord word);

/// Passes only when the core status was really read and its state is
/// running, sleeping or stalled; bits above the state are not looked at.
[[nodiscard]] std::expected<void, DspError> verifyCoreRunning(
    const RegisterRead& raw);

}  // namespace dsp
