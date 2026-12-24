// uses-cert: stamp-file GOLD 5B1F-3B39-4D52-D5AB
/// @file
/// The loudest volume the resume climbs to after a power-on. It lives here
/// until G takes it into core beside StartupVolume.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/quantity.hpp"

namespace svc {

/// Lowest and highest resume ceiling, in tenths of a decibel.
constexpr std::int32_t kMinResumeCeilingDeciDecibels = -300;
constexpr std::int32_t kMaxResumeCeilingDeciDecibels = -100;

/// Ceilings the resume may climb to: from the start-up ceiling up.
// uses-cert: stamp GOLD CEFE-3674-88E1-891B
struct ResumeCeilingRange {
    /// Quietest.
    static constexpr core::Level<core::ddB> kMin{
        kMinResumeCeilingDeciDecibels};
    /// Loudest.
    static constexpr core::Level<core::ddB> kMax{
        kMaxResumeCeilingDeciDecibels};
};

/// Ceiling of the volume the resume brings back by itself.
using ResumeCeiling =
    core::Bounded<core::Level<core::ddB>, ResumeCeilingRange>;

}  // namespace svc
