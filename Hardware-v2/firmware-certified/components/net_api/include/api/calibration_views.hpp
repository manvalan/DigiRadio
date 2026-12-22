// uses-cert: stamp-file GOLD 26E7-E94C-75C1-B27C
/// @file
/// The radio calibrations as the HTTP layer sees them.
#pragma once

#include <cstdint>

#include "api/api_constants.hpp"
#include "api/tuner_views.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"

namespace api {

/// Family of the settings of the antenna capacitor.
// uses-cert: stamp GOLD 41F3-675E-39F8-6AA8
struct AntennaCapTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Settings of the antenna capacitor; zero leaves the choice to the chip.
// uses-cert: stamp GOLD AA27-1FCC-CB43-EC5B
struct AntennaCapRange {
    /// Lowest.
    static constexpr core::Id<AntennaCapTag> kMin{
        static_cast<std::uint8_t>(kAntcapRange.min)};
    /// Highest.
    static constexpr core::Id<AntennaCapTag> kMax{
        static_cast<std::uint8_t>(kAntcapRange.max)};
};

/// Setting of the antenna capacitor.
using AntennaCap = core::Bounded<core::Id<AntennaCapTag>, AntennaCapRange>;

/// The antenna capacitor to keep for a band.
// uses-cert: stamp GOLD D1A1-E799-9B97-91CD
struct AntennaCalibration {
    /// Band it is for.
    TunerBand band = TunerBand::Fm;
    /// Setting to keep.
    AntennaCap cap = AntennaCap::fixed(AntennaCapRange::kMin);
};

}  // namespace api
