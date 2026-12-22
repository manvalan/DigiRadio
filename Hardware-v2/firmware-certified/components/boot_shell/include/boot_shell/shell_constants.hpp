// uses-cert: stamp-file GOLD 819D-C77E-5560-D621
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

/// NVS key of the image the counter belongs to: the SHA-256 of its ELF
/// file, a blob.
constexpr char kAbnormalImageKey[] = "abn_img";

/// Counter value reported when nothing usable is stored.
constexpr std::uint8_t kNoStoredCount = 0;

/// Bytes of the buffer for a stored network name: the longest name, plus the
/// string terminator the NVS read writes.
constexpr std::size_t kSafeWifiSsidBufferBytes = boot::kWifiSsidMaxBytes + 1;

/// Bytes of the buffer for a stored password: the longest one, a hex key,
/// plus the string terminator the NVS read writes.
constexpr std::size_t kSafeWifiPassBufferBytes = boot::kWifiPskHexDigits + 1;

/// NVS namespace of the access point secret of the board. This firmware
/// only reads it.
constexpr char kBoardApNamespace[] = "board_ap";

/// NVS key of the access point passphrase.
constexpr char kBoardApPassKey[] = "ap_pass";

/// Bytes of the buffer for the stored access point passphrase: the longest
/// one, plus the string terminator the NVS read writes.
constexpr std::size_t kBoardApPassBufferBytes =
    boot::kWifiPassphraseMaxBytes + 1;

/// Routes of the boot server: health, upload, recovery, maintenance, the
/// consent to confirm and the two Bluetooth commands.
constexpr std::size_t kBootRouteCount = 7;

/// Routes left to the application API on the same server, 22: nine of the
/// tuner and audio, six of the stations, one of the diagnostics, four of the
/// analog domain and two of the DSP EEPROM.
constexpr std::size_t kApplicationRouteSlots = 22;

/// Most URI handlers the HTTP server must hold. The ESP-IDF default of 8 is
/// too small for the boot routes plus the application ones.
constexpr std::size_t kMaxUriHandlers =
    kBootRouteCount + kApplicationRouteSlots;

/// Longest request body a route that reads one accepts by default,
/// in bytes. Longer bodies are refused before any byte is kept.
constexpr std::size_t kMaxRequestBodyBytes = 512;

/// Bytes read at a time from a request body into the route's block.
constexpr std::size_t kRequestBodyBlockBytes = 128;

/// Answer body of a request whose body is longer than the limit.
constexpr char kBodyTooLargeAnswer[] = "{\"error\":\"body_too_large\"}";

/// Answer body of a request whose body could not be read.
constexpr char kBodyUnreadableAnswer[] = "{\"error\":\"body_unreadable\"}";

/// Stack of the HTTP server task, in bytes. The default 4 KB is too small
/// for the password endpoint, which derives a PBKDF2 key and an SRP verifier
/// on this task; 16 KB ran the whole scenario in the emulator.
constexpr std::size_t kHttpServerStackBytes = 16384;

}  // namespace boot_shell
