// uses-cert: stamp-file GOLD 68C9-D4E3-7031-267F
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

/// The CTUN search: from 0 up every kCtunStep, at most to kCrystalTrimMax
/// (Architect, 28/12), so at most kTrimCandidates trials.
constexpr std::uint8_t kCtunStep = 4;
constexpr std::size_t kTrimCandidates = kCrystalTrimMax / kCtunStep + 1;

/// The search stops when the error grows in absolute value this many times
/// in a row.
constexpr std::size_t kTrimGrowths = 2;

/// Largest error a winning CTUN may leave: kCrystalSpread over
/// kCrystalNominal, 50 ppm.
constexpr core::Deviation<core::ppm> kTrimSearchLimit{
    static_cast<std::int32_t>(std::int64_t{kCrystalSpread.value()} *
                              core::ppm::Scale::den /
                              kCrystalNominal.value())};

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

/// The settle waited in slices, one a turn, so that a job on the radio task
/// lets the commands in: a cancel waits at most a slice.
constexpr std::int32_t kSettleSlices = 4;
constexpr core::Delay<core::ms> kSettleSlice{250};
static_assert(kSettleSlice * kSettleSlices == kSettleTime,
              "the slices add up to the settle time");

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
