// uses-cert: stamp-file GOLD A559-F1BF-25E9-D57A
/// @file
/// Limits and factory values of the crystal of the Si4684. This file holds
/// values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace radio {

/// Largest IBIAS of POWER_UP, in steps of 10 uA (AN649).
constexpr std::uint8_t kCrystalBiasMax = 127;

/// Largest CTUN of POWER_UP (AN649).
constexpr std::uint8_t kCrystalTrimMax = 63;

/// Nominal frequency of the crystal of the board.
constexpr core::Frequency<core::Hz> kCrystalNominal{19200000};

/// Widest departure from nominal that the chip accepts: 50 ppm
/// (datasheet Si4684, table 9).
constexpr core::Frequency<core::Hz> kCrystalSpread{960};

/// Bias of a board that was not calibrated (legacy v2
/// hardware_bootstrap.cpp).
constexpr std::uint8_t kDefaultCrystalBias = 72;

/// Trim of a board that was not calibrated (legacy v2
/// hardware_bootstrap.cpp).
constexpr std::uint8_t kDefaultCrystalTrim = 0;

/// Version of the crystal record kept in NVS.
constexpr std::uint8_t kXtalRecordVersion = 1;

/// Places of the fields of the NVS record: version, bias, trim, four bytes
/// of frequency (low first) and the CRC-32 of those seven (low first).
constexpr std::size_t kXtalVersionAt = 0;
constexpr std::size_t kXtalBiasAt = 1;
constexpr std::size_t kXtalTrimAt = 2;
constexpr std::size_t kXtalFrequencyAt = 3;
constexpr std::size_t kXtalCrcAt = 7;

/// Bytes of the NVS record.
constexpr std::size_t kXtalRecordBytes = 11;

/// Address of the legacy v2 record in the EEPROM U1.
constexpr std::uint8_t kLegacyXtalAddress = 0x02;

/// Places of the fields of the legacy record: bias, trim and four bytes of
/// frequency, high first.
constexpr std::size_t kLegacyBiasAt = 0;
constexpr std::size_t kLegacyTrimAt = 1;
constexpr std::size_t kLegacyFrequencyAt = 2;

/// Bytes of the legacy record.
constexpr std::size_t kLegacyXtalBytes = 6;

/// The frequency that an erased EEPROM reads as.
constexpr std::uint32_t kErasedWord = 0xFFFFFFFF;

}  // namespace radio
