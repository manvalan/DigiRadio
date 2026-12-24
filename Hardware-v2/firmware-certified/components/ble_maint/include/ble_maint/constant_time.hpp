// uses-cert: stamp-file GOLD B026-421E-0AEB-B1BB
/// @file
/// Comparison of secret bytes whose duration does not depend on where the
/// bytes differ.
#pragma once

#include <cstdint>
#include <span>

namespace ble_maint {

/// True when both spans hold the same bytes. Every byte is looked at, so the
/// time does not tell where they first differ. Spans of different lengths
/// are different (the length of a hash is not a secret).
[[nodiscard]] bool constantTimeEqual(std::span<const std::uint8_t> first,
                                     std::span<const std::uint8_t> second)
    noexcept;

}  // namespace ble_maint
