// uses-cert: stamp-file GOLD 4C5F-A989-7871-B056
/// @file
/// A preset with one band of its own.
#pragma once

#include <string_view>

#include "dsp/eq_preset.hpp"
#include "dsp/factory_presets.hpp"
#include "record_test_constants.hpp"

namespace record_test {

/// A rock curve with a notch in one stage, under that name.
// uses-cert: stamp GOLD 9503-0837-3746-BA62
inline dsp::EqPreset testPreset(std::string_view name = kShortName)
{
    const dsp::CurveBand notch{
        dsp::CurveBandType::Notch, *core::EqFrequency::make(kBandHertz),
        *core::QFactor::make(kBandQuality), *core::EqGain::make(kBandGain)};
    return {*dsp::PresetName::make(name),
            dsp::factoryCurve(dsp::FactoryPreset::Rock)
                .withBand(*core::EqStageIndex::make(kChangedStage), notch)};
}

}  // namespace record_test
