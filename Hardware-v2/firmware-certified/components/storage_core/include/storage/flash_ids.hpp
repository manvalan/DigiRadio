// uses-cert: stamp-file GOLD B0AA-4998-77D7-393E
/// @file
/// JEDEC identity bytes and sizes of the flash parts of the boards, the
/// table of the known parts, and the bytes that a blank read holds. This
/// file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "storage/jedec_id.hpp"

namespace storage {

/// Manufacturer byte of GigaDevice.
constexpr std::uint8_t kMakerGigaDevice = 0xC8;
/// Manufacturer byte of Winbond.
constexpr std::uint8_t kMakerWinbond = 0xEF;

/// Memory type byte of GD25Q128 and W25Q128JV.
constexpr std::uint8_t kTypeQ = 0x40;
/// Memory type byte of W25Q16JW.
constexpr std::uint8_t kTypeJw = 0x60;

/// Capacity byte of a 128 Mbit part.
constexpr std::uint8_t kCapacity128Mbit = 0x18;
/// Capacity byte of a 16 Mbit part.
constexpr std::uint8_t kCapacity16Mbit = 0x15;

/// Size of GD25Q128, 16 MiB.
constexpr core::Size<core::bytes> kGd25q128Bytes{16777216};
/// Size of W25Q16JW, 2 MiB.
constexpr core::Size<core::bytes> kW25q16jwBytes{2097152};
/// Size of W25Q128JV, 16 MiB.
constexpr core::Size<core::bytes> kW25q128jvBytes{16777216};

/// The parts that the boards carry; any other ID is unknown.
constexpr auto kFlashIds = std::to_array<FlashIdEntry>({
    {{kMakerGigaDevice, kTypeQ, kCapacity128Mbit},
     FlashPart::Gd25q128,
     kGd25q128Bytes},
    {{kMakerWinbond, kTypeQ, kCapacity128Mbit},
     FlashPart::W25q128jv,
     kW25q128jvBytes},
    {{kMakerWinbond, kTypeJw, kCapacity16Mbit},
     FlashPart::W25q16jw,
     kW25q16jwBytes},
});

/// Byte read when nothing drives the line high, or from erased memory.
constexpr std::uint8_t kBlankHigh = 0xFF;
/// Byte read when the line is held low.
constexpr std::uint8_t kBlankLow = 0x00;

}  // namespace storage
