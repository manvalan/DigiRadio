// uses-cert: stamp-file GOLD 7F64-8CBE-4D38-F488
/// @file
/// Mapping between OTA slot indices and partition subtypes.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Partition subtype of the OTA slot with the given index (0 or 1).
[[nodiscard]] std::uint8_t subtypeOfSlot(std::uint8_t index) noexcept;

/// OTA slot index of the partition subtype given. Only meaningful for an
/// OTA subtype; the caller checks the result against the slot count.
[[nodiscard]] std::uint8_t slotOfSubtype(std::uint8_t subtype) noexcept;

}  // namespace boot_shell
