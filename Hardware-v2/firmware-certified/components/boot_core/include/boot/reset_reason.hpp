// uses-cert: stamp-file GOLD 9C3A-381C-49F7-AFB3
/// @file
/// Mapping of the raw reset cause of the chip to the reset kind of the guard.
#pragma once

#include <cstdint>

#include "boot/reset_history.hpp"

namespace boot {

/// Cause of the last reset as the chip reports it, before any decision.
enum class RawResetReason : std::uint8_t {
    PowerOn,
    External,
    Software,
    Panic,
    InterruptWdt,
    TaskWdt,
    OtherWdt,
    Brownout,
    DeepSleep,
    Unknown
};

/// Kind of the reset for the boot guard and the health card. The three
/// watchdog causes are one kind; a cause the chip does not name is Other.
/// Any value outside the enumeration maps to Other as well.
[[nodiscard]] ResetKind mapResetReason(RawResetReason raw) noexcept;

}  // namespace boot
