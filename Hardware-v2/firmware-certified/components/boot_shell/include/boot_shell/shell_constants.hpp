// uses-cert: stamp-file GOLD 333B-DED0-7861-996B
/// @file
/// Names of the NVS storage the boot shell uses for the abnormal-reset
/// counter. Nothing here names the safe Wi-Fi credentials.
#pragma once

#include <cstdint>

namespace boot_shell {

/// NVS namespace of the abnormal-reset counter. It is the boot guard's own
/// namespace and never the namespace of the safe Wi-Fi credentials.
constexpr char kBootGuardNamespace[] = "boot_guard";

/// NVS key of the abnormal-reset counter, an unsigned 8-bit value.
constexpr char kAbnormalCountKey[] = "abn";

/// Counter value reported when nothing usable is stored.
constexpr std::uint8_t kNoStoredCount = 0;

}  // namespace boot_shell
