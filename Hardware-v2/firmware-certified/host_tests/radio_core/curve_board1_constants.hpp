// uses-cert: stamp-file GOLD 32BE-97A2-D728-E26E
/// @file
/// The antenna curve of board 1 on 29/12 (v0.14.3+8836178f, 15:16-15:18
/// UTC, channels 6D, 10C, 10D and 12A, capacitor 1 to 125 every 4): the
/// points of misure/tarature-29-12/22-antenna-final.json, RSSI in 1/256
/// dBuV as round(dB x 256) of the two decimals of the body. The answer of
/// the board was out_of_limits.
#pragma once

#include <array>
#include <cstdint>

#include "curve_test_constants.hpp"

namespace radio_test {

/// 6D.
constexpr std::array<CurveStep, 32> k29Dec6D{{
    {1, 5998}, {5, 6003}, {9, 6034}, {13, 6118}, {17, 5949}, {21, 6236},
    {25, 6372}, {29, 6531}, {33, 6587}, {37, 6595}, {41, 6659}, {45, 6548},
    {49, 6290}, {53, 6136}, {57, 6016}, {61, 5829}, {65, 5655}, {69, 5501},
    {73, 5394}, {77, 5281}, {81, 5151}, {85, 4961}, {89, 4920}, {93, 4739},
    {97, 4641}, {101, 4572}, {105, 4408}, {109, 4403}, {113, 4280},
    {117, 4201}, {121, 4099}, {125, 4083}}};

/// 10C.
constexpr std::array<CurveStep, 32> k29Dec10C{{
    {1, 11228}, {5, 11200}, {9, 11116}, {13, 11274}, {17, 11182}, {21, 11136},
    {25, 11361}, {29, 11164}, {33, 11026}, {37, 10903}, {41, 10749},
    {45, 10524}, {49, 10401}, {53, 10291}, {57, 10117}, {61, 10089},
    {65, 9920}, {69, 9869}, {73, 9687}, {77, 9574}, {81, 9477}, {85, 9382},
    {89, 9285}, {93, 9198}, {97, 9175}, {101, 9019}, {105, 8980}, {109, 8886},
    {113, 8845}, {117, 8742}, {121, 8673}, {125, 8627}}};

/// 10D.
constexpr std::array<CurveStep, 32> k29Dec10D{{
    {1, 15439}, {5, 15360}, {9, 15373}, {13, 15378}, {17, 15334}, {21, 15309},
    {25, 15337}, {29, 15429}, {33, 15250}, {37, 15173}, {41, 15004},
    {45, 14866}, {49, 14720}, {53, 14546}, {57, 14451}, {61, 14310},
    {65, 14170}, {69, 14149}, {73, 13996}, {77, 13911}, {81, 13757},
    {85, 13655}, {89, 13594}, {93, 13550}, {97, 13373}, {101, 13402},
    {105, 13266}, {109, 13230}, {113, 13176}, {117, 13061}, {121, 13069},
    {125, 12954}}};

/// 12A.
constexpr std::array<CurveStep, 32> k29Dec12A{{
    {1, 6246}, {5, 6290}, {9, 6300}, {13, 6280}, {17, 6331}, {21, 6300},
    {25, 6280}, {29, 6154}, {33, 6182}, {37, 6029}, {41, 5924}, {45, 5724},
    {49, 5619}, {53, 5545}, {57, 5417}, {61, 5330}, {65, 5248}, {69, 5107},
    {73, 5071}, {77, 5046}, {81, 4892}, {85, 4810}, {89, 4739}, {93, 4708},
    {97, 4652}, {101, 4608}, {105, 4511}, {109, 4511}, {113, 4413},
    {117, 4326}, {121, 4314}, {125, 4242}}};

/// Bests by the plateau of 0.5 dB, across a hole of one point (C5): 6D
/// 29-45 (37; the point at 29 is 128 below the top, on the edge, 127 to
/// 129 within the rounding of the body: 39 off it, and the result is the
/// same), 10C 25 alone, 10D 1-29 (15; 21 is 130 below the top, 0.51 dB, a
/// hole of one point; 33 and 37 below close it), 12A 1-25 (13).
constexpr std::uint16_t k29DecBest6D = 37;
constexpr std::uint16_t k29DecBest10C = 25;
constexpr std::uint16_t k29DecBest10D = 15;
constexpr std::uint16_t k29DecBest12A = 13;

/// Their free least squares line, VARM -653 and VARB 160, fits the band
/// (46 at 5A, 4 at 13F): it is not pinned. The bests stay 0.8, -4.3, 4.6
/// and 0.8 steps from it, within the residual of 8.
constexpr std::int16_t k29DecSlope = -653;
constexpr std::int16_t k29DecIntercept = 160;

}  // namespace radio_test
