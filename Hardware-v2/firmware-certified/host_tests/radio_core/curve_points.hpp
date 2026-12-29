// uses-cert: stamp-file GOLD 5B95-332D-A415-6B58
/// @file
/// Points and bests of the antenna curve tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "curve_test_constants.hpp"
#include "radio/curve_types.hpp"

namespace radio_test {

/// The points of one channel from the steps of a curve.
template <std::size_t N>
// uses-cert: stamp GOLD 463F-CD45-DD9B-9AEF
inline std::vector<radio::CurvePoint> pointsOf(
    std::size_t channel, const std::array<radio_test::CurveStep, N>& steps)
{
    std::vector<radio::CurvePoint> points;
    for (const radio_test::CurveStep& step : steps) {
        points.push_back({*radio::DabChannel::fromIndex(channel),
                          *radio::AntennaCapacitor::make(step.capacitor),
                          radio::FineRssi{step.q8}});
    }
    return points;
}

/// The bests of the channels, each with its capacitor.
// uses-cert: stamp GOLD BAF2-8B38-0F95-F335
inline radio::CurveBests bestsOf(
    std::span<const std::pair<std::size_t, std::uint16_t>> picks)
{
    radio::CurveBests bests;
    for (const auto& [channel, capacitor] : picks) {
        static_cast<void>(
            bests.append({*radio::DabChannel::fromIndex(channel),
                          *radio::AntennaCapacitor::make(capacitor)}));
    }
    return bests;
}

}  // namespace radio_test
