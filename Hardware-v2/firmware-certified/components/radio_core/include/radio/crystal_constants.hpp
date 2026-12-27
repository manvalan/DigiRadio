// uses-cert: stamp-file GOLD 061F-0B90-DCFC-499E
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

/// Largest IBIAS_RUN of POWER_UP (ARG13), in steps of 10 uA; 0 keeps
/// IBIAS once the oscillator runs (AN649 p.12).
constexpr std::uint8_t kCrystalRunBiasMax = 127;

/// Largest TR_SIZE of POWER_UP (ARG2 bits 3:0, AN649 p.12).
constexpr std::uint8_t kTrSizeMax = 15;

/// Largest ARG9 of POWER_UP: AN649 gives no meaning, so any byte.
constexpr std::uint8_t kPowerUpArg9Max = 0xFF;

/// IBIAS_RUN the board boots with: 240 uA, a third of IBIAS (legacy v2).
constexpr std::uint8_t kFactoryRunBias = 0x18;

/// TR_SIZE of a 19.2 MHz crystal (AN649 p.438).
constexpr std::uint8_t kFactoryTrSize = 7;

/// ARG9 every known driver writes (AN649 revision history).
constexpr std::uint8_t kFactoryArg9 = 0x10;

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

/// Readings of one station and the pause between two (legacy v1 script).
constexpr std::size_t kOffsetSamples = 20;
constexpr core::Delay<core::ms> kSamplePeriod{300};

/// Time the chip is left to settle after the tune (legacy v1 script).
constexpr core::Delay<core::ms> kSettleTime{1000};

/// Good readings needed, and how many are dropped at each end.
constexpr std::size_t kMinGoodSamples = 16;
constexpr std::size_t kTrimmedPerSide = 4;

/// Widest spread of the readings that are kept (noise seen on v1).
constexpr core::Deviation<core::ppm> kMaxSpread{40};

/// Signal a reading needs. Working values without a source, to be tried on
/// board 1: RSSI in dBuV and SNR in dB.
constexpr std::int8_t kMinRssiDbuv = 30;
constexpr std::int8_t kMinSnrDb = 20;

/// The two ends of the FREQOFF field: a reading there is out of range.
constexpr core::Deviation<core::ppm> kOffsetBottom{-256};
constexpr core::Deviation<core::ppm> kOffsetTop{254};

/// Share of the measured error that one proposal corrects (legacy v1).
constexpr core::Ratio<core::percent> kDamping{60};

/// Largest measured error that is believed.
constexpr core::Deviation<core::ppm> kMaxMeasured{150};

/// Errors up to this leave the value as it is (one step of FREQOFF).
constexpr core::Deviation<core::ppm> kUnchangedBand{2};

/// Largest difference between two stations that agree (Architect, 21/12).
constexpr core::Deviation<core::ppm> kStationAgreement{4};

/// How often the service list of a DAB ensemble is asked for while what
/// played is given back, and the pause between two tries.
constexpr std::size_t kListTries = 10;
constexpr core::Delay<core::ms> kListRetryPeriod{300};

}  // namespace radio
