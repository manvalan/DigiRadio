// uses-cert: stamp-file GOLD 36E4-9959-9BB9-B08F
/// @file
/// Waits and reply layout of the boot of the Si4684 (AN649 and the legacy
/// driver). Nothing else in the boot code holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/pin_level.hpp"
#include "core/quantity.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

/// Levels of the RSTB line: low holds the chip in reset.
constexpr core::PinLevel kRstbAsserted = core::PinLevel::Low;
constexpr core::PinLevel kRstbReleased = core::PinLevel::High;

/// Level of the SMODE line that selects SPI.
constexpr core::PinLevel kSmodeSpi = core::PinLevel::Low;

/// Time RSTB stays low.
constexpr core::Delay<core::ms> kResetLow{5};

/// Wait after RSTB goes high, before the first command.
constexpr core::Delay<core::ms> kResetSettle{20};

/// Wait after POWER_UP.
constexpr core::Delay<core::ms> kPowerUpSettle{20};

/// Wait after the ROM patch, before the next LOAD_INIT.
constexpr core::Delay<core::ms> kPatchSettle{4};

/// Bytes of one host load piece of the application image and of the ROM
/// patch: the sizes of the legacy driver, the only ones tried on the board.
constexpr std::size_t kHostLoadChunkBytes = kMaxHostLoadPayload;
constexpr std::size_t kPatchChunkBytes = 124;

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
