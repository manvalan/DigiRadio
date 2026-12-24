// uses-cert: stamp-file GOLD 2E72-9134-3096-B4DF
/// @file
/// The DSP features answer of the legacy firmware.
#include <cstddef>

#include "api/dsp_features_codec.hpp"
#include "api/json_builder.hpp"

namespace api {
namespace {

/// A value with two decimals.
template <typename Value>
// uses-cert: stamp GOLD A319-5D04-6069-9723
FormattedNumber printedOf(Value value)
{
    return {value.value(), NumberStyle::TwoDecimals};
}

/// A switch as a flag.
// uses-cert: stamp GOLD 93BE-EE78-837E-FDBE
JsonBool flagOf(SwitchState state)
{
    return {state == SwitchState::On};
}

/// Balance to TOSLINK delay, in the order of the legacy firmware.
// uses-cert: stamp GOLD D5A4-E928-8BA5-A97F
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
// uses-cert: stamp GOLD F739-BD1A-7364-2B2E
void addDynamics(JsonBuilder& body, const DynamicsSettings& dynamics)
{
    body.addBool(feature_keys::kAdaptive, flagOf(dynamics.adaptive));
    body.addNumber(feature_keys::kAdaptiveStrength,
                   printedOf(dynamics.strength));
    body.addNumber(feature_keys::kAutoLevelMaxGainDb,
                   printedOf(dynamics.autoLevel));
}

/// The trims and the equalizer stages.
// uses-cert: stamp GOLD 6A1D-738E-950F-053A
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
// uses-cert: stamp GOLD 0787-A2FA-CA5E-04CA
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

// uses-cert: stamp GOLD 9DCB-2140-D8B1-BE0A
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
