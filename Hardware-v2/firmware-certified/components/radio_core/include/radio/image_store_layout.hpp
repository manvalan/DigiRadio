// uses-cert: stamp-file GOLD 9E5D-DE09-C3EE-C7C9
/// @file
/// Proof that the image store does not touch any partition. The numbers of
/// the partitions are those of partitions.csv; a host test reads the table
/// and fails when they drift.
#pragma once

#include <cstdint>

#include "radio/image_store_constants.hpp"

namespace radio {

/// Flash chip of the board: 16 MB.
constexpr std::uint32_t kFlashSize = 0x1000000;

/// Partitions of partitions.csv, offset and size.
constexpr std::uint32_t kNvsOffset = 0x9000;
constexpr std::uint32_t kNvsSize = 0x10000;
constexpr std::uint32_t kOtaDataOffset = 0x19000;
constexpr std::uint32_t kOtaDataSize = 0x2000;
constexpr std::uint32_t kNvsKeysOffset = 0x1b000;
constexpr std::uint32_t kNvsKeysSize = 0x1000;
constexpr std::uint32_t kPhyInitOffset = 0x1c000;
constexpr std::uint32_t kPhyInitSize = 0x1000;
constexpr std::uint32_t kOta0Offset = 0x20000;
constexpr std::uint32_t kOta0Size = 0x400000;
constexpr std::uint32_t kOta1Offset = 0x420000;
constexpr std::uint32_t kOta1Size = 0x400000;
constexpr std::uint32_t kDspOffset = 0x820000;
constexpr std::uint32_t kDspSize = 0x40000;

static_assert(kNvsOffset + kNvsSize <= kOtaDataOffset);
static_assert(kOtaDataOffset + kOtaDataSize <= kNvsKeysOffset);
static_assert(kNvsKeysOffset + kNvsKeysSize <= kPhyInitOffset);
static_assert(kPhyInitOffset + kPhyInitSize <= kOta0Offset);
static_assert(kOta0Offset + kOta0Size <= kOta1Offset);
static_assert(kOta1Offset + kOta1Size <= kDspOffset);
static_assert(kDspOffset + kDspSize <= kStoreFlashOffset,
              "the image store overlaps a partition");
static_assert(kStoreFlashOffset + kStoreSize <= kFlashSize,
              "the image store ends past the flash");
static_assert(kStoreFlashOffset % kStoreSectorSize == 0);

}  // namespace radio
