// uses-cert: stamp-file GOLD 91BF-67C3-D47D-1C7C
/// @file
/// Curves of the antenna tests, worked out by hand from AN851 p. 17
/// (varactor = VARM / 1000 x f[MHz] + VARB) and not taken from the code
/// under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Places in the Band III plan (5A = 0).
constexpr std::size_t kChannel6D = 7;
constexpr std::size_t kChannel10C = 22;
constexpr std::size_t kChannel10D = 23;
constexpr std::size_t kChannel12A = 28;

/// One measured step of a curve: capacitor and RSSI in 1/256 dBuV.
// uses-cert: stamp GOLD C0FB-3B3C-931A-148C
struct CurveStep {
    std::uint16_t capacitor;
    std::int16_t q8;
};

/// Board 1 on 10C: flat within 0.5 dB from 1 to 17, then 11 dB down to
/// 125. The centre of the top is 9, the first maximum 1.
constexpr std::array<CurveStep, 8> kFlatTopCurve{{
    {1, 11059}, {5, 11008}, {9, 11059}, {13, 11008}, {17, 10982},
    {21, 10650}, {65, 9216}, {125, 8243}}};
constexpr std::uint16_t kFlatTopCentre = 9;

/// One clear peak at 40, every neighbour 1 dB or more below it.
constexpr std::array<CurveStep, 5> kPeakCurve{{
    {32, 9472}, {36, 9984}, {40, 10240}, {44, 9984}, {48, 9472}}};
constexpr std::uint16_t kPeakCapacitor = 40;

/// The same peak at 60. With 6D at 40 and 12A at 60 the line (VARM 543,
/// VARB -62) gives 33 at 5A and 68 at 13F.
constexpr std::array<CurveStep, 5> kHighPeakCurve{{
    {52, 9472}, {56, 9984}, {60, 10240}, {64, 9984}, {68, 9472}}};
constexpr std::uint16_t kHighPeakCapacitor = 60;

/// Less than 3 dB from bottom to top: noise.
constexpr std::array<CurveStep, 4> kFlatCurve{{
    {1, 5120}, {41, 5376}, {81, 5632}, {121, 5300}}};

/// 6D best at 12 and 12A best at 6: VARM = round(-6 / 36.864 x 1000) =
/// -163, VARB = round(9 + 0.163 x 205.504) = 42. Read back: 11.5 and 5.5.
constexpr std::uint16_t kBest6D = 12;
constexpr std::uint16_t kBest12A = 6;
constexpr std::int16_t kWideSlope = -163;
constexpr std::int16_t kWideIntercept = 42;
constexpr std::int32_t kReadBackTolerance = 1;

/// 6D best at 110 and 12A best at 20: VARM -2441, VARB 567, and at 5A the
/// line gives 140, past the capacitor.
constexpr std::uint16_t kSteep6D = 110;
constexpr std::uint16_t kSteep12A = 20;

/// A third channel far from the others: with 10C (213.360 MHz) at 30 the
/// line of the three is about flat at 16 (VARM -1, VARB 16), 14 steps
/// from 30 and 10 from 6, past the residual of 8.
constexpr std::uint16_t kFar10C = 30;
constexpr std::size_t kThreeChannels = 3;

/// Channels a proposal of two curves keeps.
constexpr std::size_t kWideBestCount = 2;

}  // namespace radio_test
