// uses-cert: stamp-file GOLD 08CD-0BF9-0572-C205
/// @file
/// The factory presets, built from their table.

#include "dsp/factory_presets.hpp"

#include <cstddef>
#include <utility>

#include "factory_preset_constants.hpp"

namespace dsp {

namespace {

/// The band of that stage of a preset. The table is inside every range.
// uses-cert: stamp GOLD 1721-001C-3DEF-9D79
CurveBand factoryBand(std::size_t preset, std::size_t stage)
{
    const core::Level<core::ddB> gain{kFactoryGains[preset][stage]};
    return {kFactoryShapes[stage],
            *core::EqFrequency::make(kFactoryCentres[stage]),
            *core::QFactor::make(kFactoryBandQ), *core::EqGain::make(gain)};
}

/// The bands of a preset, one per stage.
template <std::size_t... Stage>
// uses-cert: stamp GOLD 4FB2-A643-ADF4-5DF9
CurveBands factoryBands(std::size_t preset,
                        std::index_sequence<Stage...> /*stages*/)
{
    return {factoryBand(preset, Stage)...};
}

}  // namespace

// uses-cert: stamp GOLD 739A-0039-DD5F-B682
EqCurve factoryCurve(FactoryPreset which)
{
    return EqCurve(
        factoryBands(static_cast<std::size_t>(which),
                     std::make_index_sequence<core::kEqStageCount>{}));
}

// uses-cert: stamp GOLD F03D-B497-5ABD-64C8
EqPreset factoryPreset(FactoryPreset which)
{
    const auto name = kFactoryPresetNames[static_cast<std::size_t>(which)];
    return {*PresetName::make(name), factoryCurve(which)};
}

}  // namespace dsp
