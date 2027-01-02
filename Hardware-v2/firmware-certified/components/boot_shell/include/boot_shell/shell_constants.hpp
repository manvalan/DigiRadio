// uses-cert: stamp-file GOLD 555F-FB22-D404-9E96
/// @file
/// Names of the NVS storage the boot shell uses for the abnormal-reset
/// counter, and the buffer sizes of the safe Wi-Fi values it reads.
#pragma once

#include <cstddef>
#include <cstdint>

#include "boot/wifi_constants.hpp"

namespace boot_shell {

/// Wait between two looks at a running Wi-Fi scan.
constexpr core::Delay<core::ms> kScanPollStep{50};

/// Longest wait for the end of a scan that was stopped. The driver announces
/// it at once; past this the turn is given back and the end stays owed.
constexpr core::Delay<core::ms> kScanDrainLimit{1000};

/// NVS namespace of the abnormal-reset counter. It is the boot guard's own
/// namespace and never the namespace of the safe Wi-Fi credentials.
constexpr char kBootGuardNamespace[] = "boot_guard";

/// NVS key of the abnormal-reset counter, an unsigned 8-bit value.
constexpr char kAbnormalCountKey[] = "abn";

/// NVS key of the image the counter belongs to: the SHA-256 of its ELF
/// file, a blob.
constexpr char kAbnormalImageKey[] = "abn_img";

/// NVS key of the brownout counter of the board, an unsigned 8-bit value.
constexpr char kBrownoutCountKey[] = "brownouts";

/// NVS key, in the boot guard's namespace, of the one restart made after a
/// failed rejection: the SHA-256 of the ELF file of that image, a blob.
constexpr char kRejectRestartKey[] = "rej_img";

/// NVS key, in the boot guard's namespace, of the last rolled back image
/// noted: the SHA-256 of the ELF file of that image, a blob.
constexpr char kRollbackSeenKey[] = "rb_img";

/// NVS key, in the boot guard's namespace, of the reason of the last switch
/// to the safe image, one byte.
constexpr char kSafeSwitchKey[] = "safe_why";

/// Counter value reported when nothing usable is stored.
constexpr std::uint8_t kNoStoredCount = 0;

/// Bytes of the buffer for a stored network name: the longest name, plus the
/// string terminator the NVS read writes.
constexpr std::size_t kSafeWifiSsidBufferBytes = boot::kWifiSsidMaxBytes + 1;

/// Bytes of the buffer for a stored password: the longest one, a hex key,
/// plus the string terminator the NVS read writes.
constexpr std::size_t kSafeWifiPassBufferBytes = boot::kWifiPskHexDigits + 1;

/// NVS namespace of the access point secret of the board.
constexpr char kBoardApNamespace[] = "board_ap";

/// NVS key of the access point passphrase, a blob with no terminator.
constexpr char kBoardApPassKey[] = "ap_pass";

/// Bytes of the buffer for the stored access point passphrase: the longest
/// one, as the blob has no terminator.
constexpr std::size_t kBoardApPassBufferBytes =
    boot::kWifiPassphraseMaxBytes;

/// Routes of the boot server: health, upload, recovery, maintenance, the
/// consent to confirm and the two Bluetooth commands.
constexpr std::size_t kBootRouteCount = 7;

/// Routes left to the application API on the same server, one for each row
/// of its route tables. net_shell checks at compile time that they fit, so
/// the boot shell does not depend on the application API.
constexpr std::size_t kApplicationRouteSlots = 114;

/// Routes of the BLE trial image (DIGIRADIO_TRIAL_BLE): its switch on GET
/// and PUT. None in a release.
#ifdef DIGIRADIO_TRIAL_BLE
constexpr std::size_t kTrialRouteSlots = 2;
#else
constexpr std::size_t kTrialRouteSlots = 0;
#endif

/// Most URI handlers the HTTP server must hold. The ESP-IDF default of 8 is
/// too small for the boot routes plus the application ones.
constexpr std::size_t kMaxUriHandlers =
    kBootRouteCount + kApplicationRouteSlots + kTrialRouteSlots;

/// Longest request body a route that reads one accepts by default,
/// in bytes. Longer bodies are refused before any byte is kept.
constexpr core::Size<core::bytes> kMaxRequestBodyBytes{512};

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

/// Most HTTP sessions open at the same time. The ESP-IDF default of 7 left
/// no lwIP socket for the clients of the device; 10 let a second app or
/// phone join while the first one keeps its session open.
constexpr std::uint16_t kHttpMaxSessions = 10;

/// Most connections that wait to be accepted by the HTTP server, the
/// ESP-IDF default.
constexpr std::uint16_t kHttpBacklog = 5;

/// Longest a fetch of the release site takes: the deadline of the confirm
/// task.
constexpr core::Delay<core::ms> kSiteFetchDeadline{15000};

/// Bytes asked of the HTTPS client at a time, so that the deadline is
/// looked at between them.
constexpr std::size_t kSiteReadChunkBytes = 512;

/// The only status a site answer is read with.
constexpr std::uint16_t kHttpStatusOk = 200;

/// The statuses of the redirects: from the first, before the second.
constexpr std::uint16_t kHttpFirstRedirect = 300;
constexpr std::uint16_t kHttpFirstClientError = 400;

}  // namespace boot_shell
