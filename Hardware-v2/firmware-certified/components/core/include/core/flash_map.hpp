// uses-cert: stamp-file GOLD E06E-FDD1-DFBC-57D4
/// @file
/// Every region of the flash that the firmware addresses, in address order.
/// The asserts at the end keep them apart and inside the flash.
#pragma once

#include "core/flash_region.hpp"

namespace core {

/// Size of the flash chip: 16 MiB (ESP32-S31-WROOM-3-N16R16V).
constexpr Size<bytes> kFlashSize{0x1000000};

/// Source: partitions.csv, row "nvs".
constexpr FlashRegion kNvsRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x9000}}, Size<bytes>{0x10000}).value();

/// Source: partitions.csv, row "otadata".
constexpr FlashRegion kOtaDataRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x19000}}, Size<bytes>{0x2000}).value();

/// Source: partitions.csv, row "nvs_keys".
constexpr FlashRegion kNvsKeysRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x1b000}}, Size<bytes>{0x1000}).value();

/// Source: partitions.csv, row "phy_init".
constexpr FlashRegion kPhyInitRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x1c000}}, Size<bytes>{0x1000}).value();

/// Source: partitions.csv, row "ota_0".
constexpr FlashRegion kOta0Region = FlashRegion::make(
    FlashOffset{Size<bytes>{0x20000}}, Size<bytes>{0x400000}).value();

/// Source: partitions.csv, row "ota_1".
constexpr FlashRegion kOta1Region = FlashRegion::make(
    FlashOffset{Size<bytes>{0x420000}}, Size<bytes>{0x400000}).value();

/// Source: partitions.csv, row "dsp".
constexpr FlashRegion kDspRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x820000}}, Size<bytes>{0x40000}).value();

/// Si4684 image store, outside the partition table. Source:
/// radio::kStoreFlashOffset and radio::kStoreSize.
constexpr FlashRegion kImageStoreRegion = FlashRegion::make(
    FlashOffset{Size<bytes>{0x860000}}, Size<bytes>{0x200000}).value();

// Each region ends before the next one starts, so no two overlap; the
// last one ends inside the flash, so all of them do. A new region takes
// its place in this chain.
static_assert(kNvsRegion.end() <= kOtaDataRegion.start());
static_assert(kOtaDataRegion.end() <= kNvsKeysRegion.start());
static_assert(kNvsKeysRegion.end() <= kPhyInitRegion.start());
static_assert(kPhyInitRegion.end() <= kOta0Region.start());
static_assert(kOta0Region.end() <= kOta1Region.start());
static_assert(kOta1Region.end() <= kDspRegion.start());
static_assert(kDspRegion.end() <= kImageStoreRegion.start());
static_assert(kImageStoreRegion.end() <= FlashOffset{kFlashSize});

}  // namespace core
