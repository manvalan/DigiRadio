// uses-cert: stamp-file GOLD 5C96-2719-52B4-68ED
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

/// Strongest boost of the equalizer that asks for no room.
constexpr core::Level<core::ddB> kFreeEqBoost{60};

/// Part of a stronger boost that asks for no room: a stronger boost asks for
/// itself less this.
constexpr core::Level<core::ddB> kEqBoostCredit{30};

/// Largest boost of an equalizer curve.
// uses-cert: stamp GOLD 385C-6BBB-049E-688C
struct EqBoostRange {
    /// No boost.
    static constexpr core::Level<core::ddB> kMin = kUnityLevel;
    /// Highest boost of a curve.
    static constexpr core::Level<core::ddB> kMax{120};
};

}  // namespace dsp::mixer
