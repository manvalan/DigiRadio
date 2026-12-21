// uses-cert: stamp-file GOLD F8DC-0A94-071F-AD0F
/// @file
/// Values of the ESP-IDF interface the boot shell depends on: result codes,
/// partition subtypes and the reset-cause table size.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot_shell {

/// Result code of a successful ESP-IDF call (ESP_OK).
constexpr std::int32_t kEspOk = 0;

/// Result code of a lookup that finds nothing (ESP_ERR_NOT_FOUND).
constexpr std::int32_t kEspErrNotFound = 0x105;

/// Partition reference that means "no partition" (a null partition pointer).
constexpr std::uintptr_t kNoPartitionRef = 0;

/// Partition subtype of the first OTA application slot (ota_0). Slot i has
/// the subtype kFirstOtaSubtype plus i.
constexpr std::uint8_t kFirstOtaSubtype = 0x10;

/// Number of raw reset codes the chip can report, from 0 to the last one
/// (ESP_RST_SDIO included).
constexpr std::int32_t kChipResetCodeCount = 11;

}  // namespace boot_shell
