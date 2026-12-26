// uses-cert: stamp-file GOLD 18CF-E32A-E5CE-2265
/// @file
/// How much headroom each cause asks for. Values only: no function lives
/// here.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "dsp/mix_scene_constants.hpp"

namespace dsp::mixer {

/// Room asked by each open input beyond the first.
constexpr core::Level<core::ddB> kHeadroomPerInput{30};

/// Part of the boost of the equalizer that asks for no room: a stronger
/// boost asks for what is above it.
constexpr core::Level<core::ddB> kFreeEqBoost{30};

/// Largest boost of an equalizer curve.
// uses-cert: stamp GOLD 385C-6BBB-049E-688C
struct EqBoostRange {
    /// No boost.
    static constexpr core::Level<core::ddB> kMin = kUnityLevel;
    /// Highest boost of a curve.
    static constexpr core::Level<core::ddB> kMax{120};
};

}  // namespace dsp::mixer
