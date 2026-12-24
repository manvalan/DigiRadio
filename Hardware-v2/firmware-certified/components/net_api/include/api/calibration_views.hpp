// uses-cert: stamp-file GOLD D15D-5971-B9F7-ED49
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
// uses-cert: stamp GOLD 0B9D-9E0B-B593-D517
struct AntennaCapTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Settings of the antenna capacitor; zero leaves the choice to the chip.
// uses-cert: stamp GOLD BF45-11E4-AFBC-85CD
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
// uses-cert: stamp GOLD 80D3-0516-D2D6-D4A3
struct AntennaCalibration {
    /// Band it is for.
    TunerBand band = TunerBand::Fm;
    /// Setting to keep.
    AntennaCap cap = AntennaCap::fixed(AntennaCapRange::kMin);
};

}  // namespace api
