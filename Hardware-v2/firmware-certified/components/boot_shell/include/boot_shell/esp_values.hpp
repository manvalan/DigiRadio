// uses-cert: stamp-file GOLD 27CF-7E00-FD02-71E0
/// @file
/// Plain values that cross the seam between the boot shell and ESP-IDF.
/// No ESP-IDF type appears here: each value is an integer, so the logic
/// classes compile and test on the build machine.
#pragma once

#include <cstdint>
#include <expected>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

/// Raw result code of an ESP-IDF call, as the chip reports it.
using EspCode = std::int32_t;

/// Reference to a flash partition, opaque to the logic classes.
using PartitionRef = std::uintptr_t;

/// Identifier of an OTA write session, returned by the OTA begin call.
using OtaSessionId = std::uint32_t;

/// Identifier of an open NVS namespace.
using NvsSessionId = std::uint32_t;

/// Result of an ESP-IDF call: the value it produced, or the code it returned
/// when that code is not the success code.
template <typename Payload>
using EspResult = std::expected<Payload, EspCode>;

/// Access requested when an NVS namespace is opened.
enum class NvsAccess : std::uint8_t {
    ReadOnly = 0,
    ReadWrite = 1
};

}  // namespace boot_shell
