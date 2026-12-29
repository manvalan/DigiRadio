// uses-cert: stamp-file GOLD 70CC-43FB-1974-43A6
/// @file
/// Numbers of the curve of the DAB antenna (plan tarature-v0.14.3, Q11).
/// Nothing else in the curve code holds one.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

/// TEST_GET_RSSI is signed 8.8: 256 to one dBuV.
constexpr std::int32_t kFineRssiPerDb = 256;

/// The top of a curve: every point within 0.5 dB of its maximum.
constexpr std::int32_t kCurvePlateau = kFineRssiPerDb / 2;

/// The top may hold this many points below kCurvePlateau in a row: one is a
/// dip of the reading (board 1 on 10D, 29/12), two close it, so a second
/// peak past them does not move the centre (Architetto, 29/12, C5).
constexpr std::ptrdiff_t kCurvePlateauGap = 1;

/// A channel counts only when its curve rises 3 dB above its lowest point;
/// below that it is noise.
constexpr std::int32_t kCurveMinRise = 3 * kFineRssiPerDb;

/// Channels and spread in frequency a line needs: 10C and 10D alone are
/// 1.7 MHz apart, too close for a slope.
constexpr std::size_t kCurveMinChannels = 2;
constexpr core::Frequency<core::kHz> kCurveMinSpan{20000};

/// Most steps a channel may stay from the line.
constexpr double kCurveResidual = 8.0;

/// The capacitor steps a line must give on the whole Band III.
constexpr std::int32_t kVaractorMin = 1;
constexpr std::int32_t kVaractorMax = kAntCapMax;

/// A free line out of those steps at one end of the band is pinned there
/// this many steps inside the limit, so its rounded codes still give it.
constexpr std::int32_t kCurvePinMargin = 1;

/// AN851 p. 17: varactor = VARM / 1000 x f[MHz] + VARB.
constexpr double kVaractorSlopeScale = 1000.0;
constexpr double kKhzPerMhz = 1000.0;

/// Most channels of one curve.
constexpr std::size_t kCurveMaxChannels = 6;

/// The capacitors measured on each channel: from the first one up to
/// kAntCapMax, every kCurveCapStep, each read kCurveReads times with
/// kCurveReadPause before each reading.
constexpr std::uint16_t kCurveCapFirst = 1;
constexpr std::uint16_t kCurveCapStep = 4;
constexpr std::size_t kCurveReads = 3;
constexpr core::Delay<core::ms> kCurveReadPause{20};
constexpr std::size_t kCurvePointsPerChannel =
    (kAntCapMax - kCurveCapFirst) / kCurveCapStep + 1;

/// Points of the longest curve.
constexpr std::size_t kCurvePointCapacity =
    kCurveMaxChannels * kCurvePointsPerChannel;

/// The channels of a curve nobody chose: those measured on board 1, two of
/// them far apart (Architetto, 27/12, decision b).
constexpr std::array<std::string_view, 4> kCurveDefaultChannels{
    "6D", "10C", "10D", "12A"};

}  // namespace radio
