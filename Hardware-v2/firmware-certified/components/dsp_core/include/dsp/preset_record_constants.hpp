// uses-cert: stamp-file GOLD E2BE-E31E-6B49-CC9E
/// @file
/// Payload of a stored user preset (record kind Preset, little endian):
///
///   0       length of the name, 1..24
///   1..24   the name, then zeros
///   25..94  ten bands of seven bytes, from the first stage:
///             0     type
///             1..2  frequency in Hz (uint16)
///             3..4  quality in hundredths (uint16)
///             5..6  gain (int16, 0.1 dB)
///
/// An empty payload is a cleared slot. Values only: no function lives here.
#pragma once

#include <array>
#include <cstddef>

#include "core/profile_ranges.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/preset_constants.hpp"

namespace dsp {

/// Stored byte of each band type: its place here.
constexpr std::array<CurveBandType, 6> kStoredBandTypes{
    CurveBandType::LowShelf,  CurveBandType::Peak,
    CurveBandType::HighShelf, CurveBandType::HighPass,
    CurveBandType::LowPass,   CurveBandType::Notch};

/// Where the length of the name and the name are.
constexpr std::size_t kPresetNameLengthOffset = 0;
constexpr std::size_t kPresetNameOffset = 1;

/// Where the bands start.
constexpr std::size_t kPresetBandsOffset =
    kPresetNameOffset + kPresetNameMaxBytes;

/// Offsets inside a band.
constexpr std::size_t kStoredBandTypeOffset = 0;
constexpr std::size_t kStoredBandFrequencyOffset = 1;
constexpr std::size_t kStoredBandQualityOffset = 3;
constexpr std::size_t kStoredBandGainOffset = 5;

/// Bytes of a band.
constexpr std::size_t kStoredBandBytes = 7;

/// Bytes of the ten bands of a curve.
constexpr std::size_t kStoredCurveBytes =
    core::kEqStageCount * kStoredBandBytes;

/// Bytes of the whole payload.
constexpr std::size_t kPresetPayloadBytes =
    kPresetBandsOffset + kStoredCurveBytes;

}  // namespace dsp
