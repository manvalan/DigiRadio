// uses-cert: stamp-file GOLD 8171-4683-7504-EDD3
/// @file
/// Curves and expected boosts of the curve boost tests. The factory values
/// come from an independent evaluation of the RBJ cookbook cascade.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "dsp/eq_preset.hpp"

namespace dsp::test {

/// One octave above the test centre.
constexpr core::Frequency<core::Hz> kNextCentre{2000};

/// A boost below the highest, and what two neighbours of it stay under.
constexpr core::Level<core::ddB> kSingleBoost{60};
constexpr core::Level<core::ddB> kDoubleBoost{120};

/// The rounding of a boost: one tenth of dB.
constexpr int kBoostToleranceTenths = 1;

/// A factory preset and the peak of its whole curve.
// uses-cert: stamp GOLD D528-0647-9BE8-4E7D
struct FactoryBoost {
    /// Which preset.
    FactoryPreset preset;
    /// Its boost.
    core::Level<core::ddB> boost;
};

constexpr std::array<FactoryBoost, 12> kFactoryBoosts{{
    {FactoryPreset::Neutral, core::Level<core::ddB>{0}},
    {FactoryPreset::Music, core::Level<core::ddB>{24}},
    {FactoryPreset::Bass, core::Level<core::ddB>{54}},
    {FactoryPreset::Classical, core::Level<core::ddB>{11}},
    {FactoryPreset::Voice, core::Level<core::ddB>{40}},
    {FactoryPreset::Night, core::Level<core::ddB>{23}},
    {FactoryPreset::Rock, core::Level<core::ddB>{82}},
    {FactoryPreset::Pop, core::Level<core::ddB>{61}},
    {FactoryPreset::Dance, core::Level<core::ddB>{73}},
    {FactoryPreset::Live, core::Level<core::ddB>{49}},
    {FactoryPreset::LargeHall, core::Level<core::ddB>{80}},
    {FactoryPreset::Jazz, core::Level<core::ddB>{31}},
}};

}  // namespace dsp::test
