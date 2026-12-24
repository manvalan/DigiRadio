// uses-cert: stamp-file GOLD 586D-7CDC-88A1-3825
/// @file
/// The band sweep as the HTTP layer sees it.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "api/tuner_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Where the sweep is.
enum class SpectrumState : std::uint8_t { Idle, Running, Done, Failed };

/// One measured channel. The app requires the level: a port gives it for
/// every point it lists.
// uses-cert: stamp GOLD 8CFD-4FB3-B2C1-606D
struct SpectrumPoint {
    /// Frequency of the channel.
    core::Frequency<core::kHz> frequency{0};
    /// Name of the Band III channel; empty in FM.
    std::string channel{};
    /// Signal strength.
    std::optional<core::Level<core::dBuV>> level{};
    /// Signal to noise ratio.
    std::optional<core::Level<core::dB>> snr{};
    /// Carrier to noise ratio of a locked DAB channel.
    std::optional<core::Level<core::dB>> cnr{};
    /// Fast information channel quality of a locked DAB channel.
    std::optional<core::Ratio<core::percent>> ficQuality{};
};

/// The sweep and the points it has so far.
// uses-cert: stamp GOLD 66A3-9FB3-58AD-8CE9
struct SpectrumView {
    /// Where it is.
    SpectrumState state = SpectrumState::Idle;
    /// Band swept.
    TunerBand band = TunerBand::Fm;
    /// Part of the band done.
    core::Ratio<core::percent> progress{0};
    /// Channels measured, in rising frequency.
    std::vector<SpectrumPoint> points{};
};

}  // namespace api
