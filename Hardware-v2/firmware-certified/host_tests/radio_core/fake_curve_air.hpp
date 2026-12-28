// uses-cert: stamp-file GOLD 18C8-0BB1-3FA8-175A
/// @file
/// The antenna on the air: TEST_GET_RSSI answers the RSSI the test gives
/// to the channel and the capacitor of the last DAB tune.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <utility>
#include <vector>

#include "curve_job_test_constants.hpp"

namespace radio_test {

/// The channel and the capacitor of a DAB tune.
using CurveTune = std::pair<std::uint8_t, std::uint16_t>;

/// Answers TEST_GET_RSSI and keeps the DAB tunes.
// uses-cert: stamp GOLD 287F-295D-A3CE-6494
class FakeCurveAir {
public:
    /// RSSI in 1/256 dBuV of a channel tuned with a capacitor.
    std::function<std::int16_t(std::uint8_t, std::uint16_t)> rssi =
        [](std::uint8_t, std::uint16_t) { return std::int16_t{0}; };
    /// The reading refused, counted from 1; none when 0.
    std::size_t refuse = 0;
    /// The DAB tunes seen, in order.
    std::vector<CurveTune> tunes;
    /// The readings asked.
    std::size_t readings = 0;

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD 23BC-1311-C0B1-2E99
    void note(std::span<const std::uint8_t> out)
    {
        if (out.front() == kCurveTuneOp) {
            tuned_ = {out[kCurveTuneChannelAt],
                      static_cast<std::uint16_t>(
                          out[kCurveTuneCapLowAt] |
                          (out[kCurveTuneCapHighAt] << kCurveByteBits))};
            tunes.push_back(tuned_);
        }
        if (out.front() == kCurveRssiOp) {
            ++readings;
        }
    }

    /// Writes the reply of TEST_GET_RSSI; whether it was one.
    // uses-cert: stamp GOLD 99E0-ABD2-BC53-D34A
    bool answer(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        if (last != kCurveRssiOp || in.size() < kCurveStatusEnd) {
            return false;
        }
        std::ranges::fill(in, std::uint8_t{0});
        in[kCurveStatusAt] =
            readings == refuse ? kCurveRefused : kCurveReady;
        if (in.size() >= kCurveReplyEnd) {
            const auto bits = static_cast<std::uint16_t>(
                rssi(tuned_.first, tuned_.second));
            in[kCurveRssiLowAt] = static_cast<std::uint8_t>(bits);
            in[kCurveRssiHighAt] =
                static_cast<std::uint8_t>(bits >> kCurveByteBits);
        }
        return true;
    }

private:
    CurveTune tuned_{};
};

}  // namespace radio_test
