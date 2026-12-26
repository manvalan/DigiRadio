// uses-cert: stamp-file GOLD B91A-6B17-F90B-F541
/// @file
/// Where the factory calibration of the die sensor of the ESP32-S31 lies in
/// the eFuse, and the limit of a plausible offset. Values only.
///
/// The layout is taken from ESP-IDF v6.1.1, which the radio does not use:
/// components/efuse/esp32s31/esp_efuse_table.csv line 242,
/// "TEMP_CALIBRATION, EFUSE_BLK2, 128, 10", added by commit 5e4376289c
/// ("support efuse calibration on esp32s31"); sign and magnitude, BIT(9) the
/// sign, tenths of a degree. ESP-IDF v6.1.0 has no such field and its driver
/// corrects nothing (ricerca/gruppo-batteria-A-ricerca.md, A3).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace power {

/// The 32-bit word of EFUSE_BLK2 (SYS_DATA_PART1) that holds it: bit 128
/// is word 4, bit 0.
constexpr std::uint32_t kTempCalWord = 4;

/// The bits of the field, the sign among them.
constexpr std::uint32_t kTempCalFieldMask = 0x3FF;

/// The sign bit of the field: set means a negative offset.
constexpr std::uint32_t kTempCalSignMask = 0x200;

/// The magnitude bits of the field.
constexpr std::uint32_t kTempCalMagnitudeMask = 0x1FF;

/// The largest offset taken as a calibration; beyond it the field is
/// invalid. A choice (10 degrees), to be confirmed on the three boards.
constexpr core::TemperatureInterval<core::ddegC> kDieOffsetPlausible{100};

}  // namespace power
