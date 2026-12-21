// uses-cert: stamp-file GOLD 0605-1AD3-0720-92BE
/// @file
/// Timing and policy values of the boot path.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot {

/// Length of the window after reset in which a held BOOT button selects the
/// safe image.
constexpr std::uint32_t kRecoveryWindowMs = 5000;

/// Time BOOT must stay pressed inside the recovery window to pick the safe
/// image.
constexpr std::uint32_t kRecoveryHoldMs = 3000;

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

/// Short pause between the reply to a restart request and the reboot.
constexpr std::uint32_t kRestartDelayMs = 1000;

/// Bytes of the factory identifier of the EEPROM U1, an EUI-64.
constexpr std::size_t kEui64Bytes = 8;

/// Value of every byte of an erased memory.
constexpr std::uint8_t kErasedByte = 0xFF;

/// Digits of the serial number, in upper case as the legacy firmware.
constexpr char kSerialHexDigits[] = "0123456789ABCDEF";

}  // namespace boot
