// uses-cert: stamp-file GOLD 0049-6ABB-E6DB-035E
/// @file
/// Timing and policy values of the boot path.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot {

/// Length of the window after reset in which a held BOOT button selects the
/// safe image.
constexpr std::uint32_t kRecoveryWindowMs = 5000;

/// Time BOOT must stay pressed to pick the safe image. The press must start
/// inside the recovery window; the hold may end after it.
constexpr std::uint32_t kRecoveryHoldMs = 3000;

/// Hard end of the sampling of the button: the latest a press that started
/// inside the window can complete its hold.
constexpr std::uint32_t kRecoverySamplingLimitMs =
    kRecoveryWindowMs + kRecoveryHoldMs;

/// Sampling period of the BOOT button during the recovery window.
constexpr std::uint32_t kButtonPollMs = 20;

/// Consecutive samples a level must hold before it is believed, so that
/// contact bounce does not restart or cancel the hold.
constexpr std::uint8_t kDebounceSamples = 2;

/// Level read on the BOOT pin while the button is pressed (active low).
constexpr std::uint8_t kButtonPressedLevel = 0;

/// GPIO of the BOOT button on board v2.
constexpr std::uint8_t kBootButtonGpio = 61;

/// Abnormal resets in a row that send the device to the safe image.
constexpr std::uint8_t kMaxAbnormalResets = 3;

/// Stability window approved by the Architect: ten minutes (600 s). Shorter
/// windows confirm an image before it has proved itself under load.
constexpr std::uint32_t kApprovedStabilityWindowMs = 600000;

/// Uptime after which a boot counts as stable and may be confirmed.
constexpr std::uint32_t kStabilityWindowMs = kApprovedStabilityWindowMs;

/// Lowest stability window the product accepts; the approved value.
constexpr std::uint32_t kMinimumStabilityWindowMs = kApprovedStabilityWindowMs;

static_assert(kStabilityWindowMs >= kMinimumStabilityWindowMs,
              "the stability window must not drop below the approved value");
static_assert(kMinimumStabilityWindowMs >= 600000,
              "the minimum stability window must be ten minutes");

/// Period of the task that asks the boot policy whether to confirm the image.
constexpr std::uint32_t kConfirmPollMs = 1000;

/// Period of the self-test recheck. It is slower than the confirm poll so
/// that the checks, which read the board, do not run at every poll.
constexpr std::uint32_t kRecheckPeriodMs = 10000;

static_assert(kRecheckPeriodMs >= kConfirmPollMs,
              "the recheck must not run more often than the confirm poll");

/// Silence of a supervised task after which it counts as stuck.
constexpr std::uint32_t kHeartbeatTimeoutMs = 5000;

/// Number of self-test checks the boot path records, one per CheckId.
constexpr std::size_t kCheckCount = 6;

/// Number of boot tasks the heartbeat monitor can supervise at once.
constexpr std::size_t kMaxSupervisedTasks = 4;

/// Uptime after which a board with no credentials and no BLE way in leaves
/// for the safe image.
constexpr std::uint32_t kNoCredentialsSafeDelayMs = 120000;

/// Short pause between the reply to a restart request and the reboot.
constexpr std::uint32_t kRestartDelayMs = 1000;

/// Bytes of the factory identifier of the EEPROM U1, an EUI-64.
constexpr std::size_t kEui64Bytes = 8;

/// Bytes of the EUI-48 the legacy firmware reads at address 0xFA of the
/// EEPROM: the last bytes of the EUI-64, which starts at 0xF8.
constexpr std::size_t kEui48Bytes = 6;

/// First byte of the EUI-64 that belongs to the legacy serial number.
constexpr std::size_t kSerialEuiOffset = kEui64Bytes - kEui48Bytes;

/// Serial number of an EEPROM that was not read, as the legacy firmware.
constexpr char kSerialUnknown[] = "unknown";

/// Bytes of the SHA-256 of the ELF file in the app descriptor.
constexpr std::size_t kElfSha256Bytes = 32;

/// Hexadecimal digits of the ELF SHA-256 shown in fw.
constexpr std::size_t kFwShaDigits = 8;

/// The fw member is "<version>+<first kFwShaDigits of the ELF SHA-256>",
/// in lower case as ESP-IDF prints it. A piece that was not read is left
/// out, the separator going with the SHA: "<version>", "+<sha>" or "".
constexpr char kFwShaSeparator = '+';

/// Value of every byte of an erased memory.
constexpr std::uint8_t kErasedByte = 0xFF;

/// Digits of the serial number and of the EUI-64, upper case as the legacy.
constexpr char kSerialHexDigits[] = "0123456789ABCDEF";

}  // namespace boot
