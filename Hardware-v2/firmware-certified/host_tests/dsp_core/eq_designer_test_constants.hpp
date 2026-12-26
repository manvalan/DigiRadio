// uses-cert: stamp-file GOLD CAB3-9B2E-0A69-12DC
/// @file
/// Points, gains and tolerances of the frequency response tests.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "dsp/eq_preset.hpp"

namespace dsp::test {

/// A band in the middle, and points two decades below and above it.
constexpr core::Frequency<core::Hz> kPeakCentre{200};
constexpr double kFarBelowPeakHz = 2.0;
constexpr double kFarAbovePeakHz = 20000.0;

/// Corner of the shelves and of the passes, and points well past it.
constexpr core::Frequency<core::Hz> kCorner{1000};
constexpr double kWellBelowHz = 10.0;
constexpr double kDecadeBelowHz = 100.0;
constexpr double kDecadeAboveHz = 10000.0;
constexpr double kWellAboveHz = 23000.0;

constexpr core::Level<core::ddB> kShapeBoost{90};
constexpr core::Level<core::ddB> kShapeCut{-90};

constexpr double kButterworthQ = 0.71;
constexpr double kCornerDb = -3.0;
constexpr double kStopDb = -35.0;
constexpr double kNotchDb = -60.0;

constexpr double kResponseToleranceDb = 0.1;
constexpr double kFlatToleranceDb = 0.000001;

constexpr std::array<double, 5> kSweepHz{20.0, 100.0, 1000.0, 10000.0,
                                         20000.0};

constexpr std::array<FactoryPreset, 12> kEveryPreset{
    FactoryPreset::Neutral,   FactoryPreset::Music,
    FactoryPreset::Bass,      FactoryPreset::Classical,
    FactoryPreset::Voice,     FactoryPreset::Night,
    FactoryPreset::Rock,      FactoryPreset::Pop,
    FactoryPreset::Dance,     FactoryPreset::Live,
    FactoryPreset::LargeHall, FactoryPreset::Jazz};

}  // namespace dsp::test
