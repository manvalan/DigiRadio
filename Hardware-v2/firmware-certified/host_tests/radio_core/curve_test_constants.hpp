// uses-cert: stamp-file GOLD FA72-A141-CE8B-234E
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

/// The maximum (40 dBuV at 9) is right of 1 and 5, still within 0.5 dB
/// of it: the top is 1 to 9, its centre 5, the first maximum 9.
constexpr std::array<CurveStep, 5> kLeftTopCurve{{
    {1, 10190}, {5, 10140}, {9, 10240}, {13, 9216}, {17, 7168}}};
constexpr std::uint16_t kLeftTopCentre = 5;

/// 9 is exactly 0.5 dB (128) below the maximum at 5: it is on the top,
/// 5 to 9, whose centre is 7.
constexpr std::array<CurveStep, 5> kEdgeTopCurve{{
    {1, 9216}, {5, 10240}, {9, 10112}, {13, 9216}, {17, 7168}}};
constexpr std::uint16_t kEdgeTopCentre = 7;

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

/// VARM 1000 and VARB -100: 1 step per MHz, 75 at 5A (174.928 MHz) but
/// 139 at 13F (239.200 MHz), past the capacitor at the top of the band
/// only.
constexpr std::int16_t kHighOutSlope = 1000;
constexpr std::int16_t kHighOutIntercept = -100;
constexpr std::int32_t kHighOutAt5A = 75;
constexpr std::int32_t kHighOutAt13F = 139;
constexpr std::size_t kChannel5A = 0;
constexpr std::size_t kChannel13F = 37;

/// A third channel far from the others: with 10C (213.360 MHz) at 30 the
/// line of the three is about flat at 16 (VARM -1, VARB 16), 14 steps
/// from 30 and 10 from 6, past the residual of 8.
constexpr std::uint16_t kFar10C = 30;
constexpr std::size_t kThreeChannels = 3;

/// Channels a proposal of two curves keeps.
constexpr std::size_t kWideBestCount = 2;

/// Massa (Q11i): 10C (213.360 MHz), 10D (215.072) and 12A (223.936) are
/// 10.576 MHz apart, under the 20 of a slope. Bests 9, 5 and 13: VARM 0,
/// VARB (9 + 5 + 13) / 3 = 9, and each best is within 4 of it.
constexpr std::uint16_t kNear10C = 9;
constexpr std::uint16_t kNear10D = 5;
constexpr std::uint16_t kNear12A = 13;
constexpr std::int16_t kNearIntercept = 9;

/// Bests 9 and 6: the mean 7.5 is rounded up to 8.
constexpr std::uint16_t kHalf10D = 6;
constexpr std::int16_t kHalfIntercept = 8;

/// Every near channel on the flat top of board 1: VARB 9.
constexpr std::int16_t kFlatTopIntercept = 9;

}  // namespace radio_test
