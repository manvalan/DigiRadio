// uses-cert: stamp-file GOLD DF94-5E3F-DACA-5CC9
/// @file
/// What the app asks of an output.

#include <array>
#include <chrono>
#include <cstddef>
#include <span>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/output_codec.hpp"
#include "api/sound_v6_keys.hpp"
#include "dsp/speaker_correction.hpp"
#include "sound_json.hpp"

namespace api {

namespace {

/// The power asked, if any; only the optical output can be off.
// uses-cert: stamp GOLD 6B89-C426-A2BD-0E74
Parsed<std::optional<dsp::mixer::OutputPower>> powerOf(
    const JsonObject& body, dsp::MixerOutput output)
{
    using Power = std::optional<dsp::mixer::OutputPower>;
    const auto at = asBody(wordOf(body, {keys::kPower, words::kPowers}));
    if (!at) {
        return std::unexpected(at.error());
    }
    if (!*at) {
        return Power{};
    }
    const auto power = static_cast<dsp::mixer::OutputPower>(**at);
    if (power == dsp::mixer::OutputPower::Off &&
        output != dsp::MixerOutput::Toslink) {
        return refused(SoundRefusal::AlwaysOn);
    }
    return Power{power};
}

/// The five numbers of one stage, each required.
// uses-cert: stamp GOLD E1C2-315C-6364-67C2
std::expected<dsp::ImportedBiquad, ApiError> numbersOf(
    const JsonObject& stage)
{
    dsp::ImportedBiquad read{};
    const std::array members{
        std::pair{keys::kFeedforward0, &read.b0},
        std::pair{keys::kFeedforward1, &read.b1},
        std::pair{keys::kFeedforward2, &read.b2},
        std::pair{keys::kFeedback1, &read.a1},
        std::pair{keys::kFeedback2, &read.a2}};
    for (const auto& [name, target] : members) {
        const auto value = stage.decimal(name);
        if (!value) {
            return std::unexpected(value.error());
        }
        *target = *value;
    }
    return read;
}

/// The words of one stage, or the refusal of its filter.
// uses-cert: stamp GOLD 4CF2-B84C-A32E-F57A
Parsed<dsp::BiquadCoeffs> wordsOfStage(const dsp::ImportedBiquad& stage)
{
    const auto words = dsp::importCoeffs(stage);
    if (words) {
        return *words;
    }
    return refused(words.error() == dsp::CoeffError::Unstable
                       ? SoundRefusal::UnstableFilter
                       : SoundRefusal::OutOfRange);
}

/// The correction of a list of stages, from the first.
// uses-cert: stamp GOLD AB32-7093-CAB3-81FE
Parsed<CorrectionRequest> correctionOf(const JsonArray& list,
                                       dsp::MixerOutput output)
{
    if (list.size() > dsp::correctionStages(output).value()) {
        return refused(SoundRefusal::TooManyStages);
    }
    ImportedStages imported;
    imported.fill({1, 0, 0, 0, 0});
    std::array<dsp::BiquadCoeffs, dsp::kMaxCorrectionStages> words{};
    for (std::size_t at = 0; at < list.size(); ++at) {
        const auto read = asBody(list.object(at).and_then(numbersOf));
        const auto stage = read.and_then(wordsOfStage);
        if (!stage) {
            return std::unexpected(stage.error());
        }
        imported[at] = *read;
        words[at] = *stage;
    }
    return CorrectionRequest{*dsp::SpeakerCorrection::make(
        output, std::span{words}.first(list.size())), imported};
}

/// The correction asked, if any.
// uses-cert: stamp GOLD 32C0-F7CD-34E2-F00C
Parsed<std::optional<CorrectionRequest>> askedCorrection(
    const JsonObject& body, dsp::MixerOutput output)
{
    using Asked = std::optional<CorrectionRequest>;
    const auto list =
        asBody(optionalOf(body.array(keys::kCorrection)));
    if (!list) {
        return std::unexpected(list.error());
    }
    if (!*list) {
        return Asked{};
    }
    return correctionOf(**list, output).transform(
        [](const CorrectionRequest& request) { return Asked{request}; });
}

/// The delay asked, if any; only the optical output has one.
// uses-cert: stamp GOLD FB40-92A4-4528-C7B4
Parsed<std::optional<dsp::ToslinkDelay>> delayOf(const JsonObject& body,
                                                 dsp::MixerOutput output)
{
    using Delay = std::optional<dsp::ToslinkDelay>;
    const auto time = asBody(optionalOf(body.integer(keys::kDelayMs)));
    if (!time) {
        return std::unexpected(time.error());
    }
    if (!*time) {
        return Delay{};
    }
    if (output != dsp::MixerOutput::Toslink) {
        return std::unexpected(BodyFailure{ApiError::OutOfRange});
    }
    const auto delay =
        dsp::ToslinkDelay::make(std::chrono::milliseconds{**time});
    if (!delay) {
        return refused(SoundRefusal::OutOfRange);
    }
    return Delay{*delay};
}

/// Every part of a body: at least one.
// uses-cert: stamp GOLD 2ECA-2DE5-1550-6F1B
Parsed<OutputChange> changeOf(const JsonObject& body,
                              dsp::MixerOutput output)
{
    const auto power = powerOf(body, output);
    if (!power) {
        return std::unexpected(power.error());
    }
    const auto correction = askedCorrection(body, output);
    if (!correction) {
        return std::unexpected(correction.error());
    }
    return delayOf(body, output).and_then(
        [&](const std::optional<dsp::ToslinkDelay>& delay)
            -> Parsed<OutputChange> {
            if (!*power && !*correction && !delay) {
                return std::unexpected(
                    BodyFailure{ApiError::MissingField});
            }
            return OutputChange{*power, *correction, delay};
        });
}

}  // namespace

// uses-cert: stamp GOLD ADFF-3ACE-47FC-F101
Parsed<OutputChange> parseOutputChange(dsp::MixerOutput output,
                                       std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(
        [output](const JsonObject& object) {
            return changeOf(object, output);
        });
}

}  // namespace api
