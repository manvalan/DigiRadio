// uses-cert: stamp-file GOLD CB04-CCB7-ABD7-6B27
/// @file
/// Waits and reply layout of the boot of the Si4684 (AN649 and the legacy
/// driver). Nothing else in the boot code holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/radio_constants.hpp"

namespace radio {

/// Levels of the RSTB line: low holds the chip in reset.
constexpr std::uint8_t kRstbAsserted = 0;
constexpr std::uint8_t kRstbReleased = 1;

/// Time RSTB stays low.
constexpr std::uint32_t kResetLowMs = 5;

/// Wait after RSTB goes high, before the first command.
constexpr std::uint32_t kResetSettleMs = 20;

/// Wait after POWER_UP.
constexpr std::uint32_t kPowerUpSettleMs = 20;

/// Wait after the ROM patch, before the next LOAD_INIT.
constexpr std::uint32_t kPatchSettleMs = 4;

/// Bytes of one host load piece of the patch and of the application image.
constexpr std::size_t kHostLoadChunkBytes = kMaxHostLoadPayload;

/// IMAGE field of GET_SYS_STATE: which firmware runs.
constexpr std::uint8_t kImageBootloader = 0;
constexpr std::uint8_t kImageFmApplication = 1;
constexpr std::uint8_t kImageDabApplication = 2;

/// Bytes read for GET_SYS_STATE: lead-in, status, RESP4 and RESP5.
constexpr std::size_t kSysStateReplyBytes = 7;

/// Bytes read for GET_PART_INFO, as the legacy driver reads them.
constexpr std::size_t kPartInfoReplyBytes = 12;

/// Positions inside the payload of GET_PART_INFO: chip revision, ROM id
/// and part number (two bytes, low byte first).
constexpr std::size_t kPartInfoRevisionAt = 0;
constexpr std::size_t kPartInfoRomIdAt = 1;
constexpr std::size_t kPartInfoPartAt = 4;

}  // namespace radio
