// uses-cert: stamp-file GOLD 49C8-1579-80AF-04AF
/// @file
/// An output as the app reads it.

#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/output_codec.hpp"
#include "api/sound_v6_keys.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp/speaker_correction.hpp"

namespace api {

namespace {

/// The five numbers of one stage, as they were given.
// uses-cert: stamp GOLD CF28-3145-5778-0197
JsonBuilder stageBody(const dsp::ImportedBiquad& stage)
{
    const auto number = [](double value) {
        return FormattedNumber{value, NumberStyle::General};
    };
    JsonBuilder body;
    body.addNumber(keys::kFeedforward0, number(stage.b0));
    body.addNumber(keys::kFeedforward1, number(stage.b1));
    body.addNumber(keys::kFeedforward2, number(stage.b2));
    body.addNumber(keys::kFeedback1, number(stage.a1));
    body.addNumber(keys::kFeedback2, number(stage.a2));
    return body;
}

}  // namespace

// uses-cert: stamp GOLD FB5E-00D3-614B-A9A8
std::string serializeOutput(const OutputView& view)
{
    const std::size_t stages = dsp::correctionStages(view.output).value();
    JsonArrayBuilder correction;
    for (std::size_t at = 0; at < stages; ++at) {
        correction.addObject(stageBody(view.correction[at]));
    }
    JsonBuilder body;
    body.addText(keys::kId, dsp::nameOf(view.output));
    body.addText(keys::kPower,
        words::kPowers[static_cast<std::size_t>(view.power)]);
    body.addUnsigned(keys::kStages, stages);
    body.addArray(keys::kCorrection, correction);
    if (view.output == dsp::MixerOutput::Toslink) {
        body.addSigned(keys::kDelayMs, view.delay.count());
    }
    return body.str();
}

}  // namespace api
