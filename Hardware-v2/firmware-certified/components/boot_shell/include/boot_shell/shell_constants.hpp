// uses-cert: stamp-file GOLD 950A-B439-A5B0-5293
/// @file
/// Names of the NVS storage the boot shell uses for the abnormal-reset
/// counter, and the buffer sizes of the safe Wi-Fi values it reads.
#pragma once

#include <cstddef>
#include <cstdint>

#include "boot/wifi_constants.hpp"

namespace boot_shell {

/// NVS namespace of the abnormal-reset counter. It is the boot guard's own
/// namespace and never the namespace of the safe Wi-Fi credentials.
constexpr char kBootGuardNamespace[] = "boot_guard";

/// NVS key of the abnormal-reset counter, an unsigned 8-bit value.
constexpr char kAbnormalCountKey[] = "abn";

/// Counter value reported when nothing usable is stored.
constexpr std::uint8_t kNoStoredCount = 0;

/// Bytes of the buffer for a stored network name: the longest name, plus the
/// string terminator the NVS read writes.
constexpr std::size_t kSafeWifiSsidBufferBytes = boot::kWifiSsidMaxBytes + 1;

/// Bytes of the buffer for a stored passphrase: the longest passphrase, plus
/// the string terminator the NVS read writes.
constexpr std::size_t kSafeWifiPassBufferBytes =
    boot::kWifiPassphraseMaxBytes + 1;

}  // namespace boot_shell
