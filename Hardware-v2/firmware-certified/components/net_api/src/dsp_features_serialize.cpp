// uses-cert: stamp-file GOLD 8E65-D215-CE8E-7CD8
/// @file
/// The DSP features answer of the legacy firmware.
#include <cstddef>

#include "api/dsp_features_codec.hpp"
#include "api/json_builder.hpp"

namespace api {
namespace {

/// A value with two decimals.
template <typename Value>
// uses-cert: stamp GOLD 1037-DA20-76F3-C865
FormattedNumber printedOf(Value value)
{
    return {value.value(), NumberStyle::TwoDecimals};
}

/// A switch as a flag.
// uses-cert: stamp GOLD 58CA-8985-00C6-1004
JsonBool flagOf(SwitchState state)
{
    return {state == SwitchState::On};
}

/// Balance to TOSLINK delay, in the order of the legacy firmware.
// uses-cert: stamp GOLD BCEB-099B-181C-A535
void addSwitches(JsonBuilder& body, const DspFeatureSettings& settings)
{
    const auto& [balance, width, mono, delay] = settings.stage;
    const auto& tone = settings.tone;
    body.addNumber(feature_keys::kBalance, printedOf(balance));
    body.addNumber(feature_keys::kWidth, printedOf(width));
    body.addBool(feature_keys::kMono, flagOf(mono));
    body.addBool(feature_keys::kLoudness, flagOf(tone.loudness));
    body.addBool(feature_keys::kNightMode, flagOf(tone.nightMode));
    body.addBool(feature_keys::kBassEnhancer, flagOf(tone.bassEnhancer));
    body.addNumber(feature_keys::kBassIntensity,
                   printedOf(tone.bassIntensity));
    body.addNumber(feature_keys::kDuckDb, printedOf(settings.dynamics.duck));
    body.addNumber(feature_keys::kToslinkDelayMs, printedOf(delay));
}

/// The adaptive switch, its strength and the automatic level.
// uses-cert: stamp GOLD C82C-176D-CDB1-18E6
void addDynamics(JsonBuilder& body, const DynamicsSettings& dynamics)
{
    body.addBool(feature_keys::kAdaptive, flagOf(dynamics.adaptive));
    body.addNumber(feature_keys::kAdaptiveStrength,
                   printedOf(dynamics.strength));
    body.addNumber(feature_keys::kAutoLevelMaxGainDb,
                   printedOf(dynamics.autoLevel));
}

/// The trims and the equalizer stages.
// uses-cert: stamp GOLD F1C0-91EA-083F-45B0
void addBands(JsonBuilder& body, const DspFeatureSettings& settings)
{
    for (std::size_t input = 0; input < kTrimInputs; ++input) {
        body.addNumber(feature_keys::kTrims[input],
                       printedOf(settings.trims[input].level));
    }
    for (std::size_t stage = 0; stage < kEqTailStages; ++stage) {
        const auto& keys = feature_keys::kEqTail[stage];
        const EqTailBand& band = settings.eq[stage];
        body.addNumber(keys.gain, printedOf(band.gain));
        body.addNumber(keys.frequency, printedOf(band.frequency));
        body.addNumber(keys.q, printedOf(band.q));
    }
}

/// What the adaptive sound does and whose program runs.
// uses-cert: stamp GOLD C620-4B81-21EA-8411
void addState(JsonBuilder& body, const DspFeaturesView& view)
{
    body.addText(feature_keys::kAdaptiveContent,
                 feature_keys::kContentNames[static_cast<std::size_t>(
                     view.adaptive.content)]);
    JsonArrayBuilder gains;
    for (const AdaptiveStage& stage : view.adaptive.stages) {
        gains.addNumber(printedOf(stage.gain));
    }
    body.addArray(feature_keys::kAdaptiveGainsDb, gains);
    body.addBool(feature_keys::kForeignProgram,
                 {view.foreign == ProgramOrigin::Foreign});
}

}  // namespace

// uses-cert: stamp GOLD 4F53-9CA7-BDD3-685C
std::string serializeDspFeatures(const DspFeaturesView& view)
{
    JsonBuilder body;
    addSwitches(body, view.settings);
    addDynamics(body, view.settings.dynamics);
    addBands(body, view.settings);
    addState(body, view);
    body.addText(feature_keys::kTest,
                 feature_keys::kSignalNames[static_cast<std::size_t>(
                     view.settings.test)]);
    return body.str();
}

}  // namespace api
