// uses-cert: stamp-file GOLD AC15-C789-97F1-7BC8
/// @file
/// What the app asks of the equalizer.

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "api/equalizer_codec.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/sound_v6_constants.hpp"
#include "api/sound_v6_keys.hpp"
#include "core/eq_stage.hpp"
#include "dsp/factory_presets.hpp"
#include "mixer_json.hpp"
#include "sound_refs.hpp"

namespace api {

namespace {

/// The frequency and the quality of a band, checked.
// uses-cert: stamp GOLD E4FF-19FA-F6C4-F5E7
struct Shape {
    core::EqFrequency frequency;
    core::QFactor quality;
};

/// The frequency of a number of Hz, to the hertz.
// uses-cert: stamp GOLD 20BE-F030-8736-B411
Parsed<core::EqFrequency> frequencyOf(double hertz)
{
    const double held = std::clamp(hertz, -kReadBoundHz, kReadBoundHz);
    const auto frequency = core::EqFrequency::make(
        core::Frequency<core::Hz>{
            static_cast<core::Frequency<core::Hz>::Rep>(std::lround(held))});
    if (!frequency) {
        return refused(SoundRefusal::OutOfRange);
    }
    return *frequency;
}

/// The frequency and quality members of a band.
// uses-cert: stamp GOLD AEF1-8DE4-7BFC-C808
Parsed<Shape> shapeOf(const JsonObject& entry)
{
    const auto hertz = asBody(entry.decimal(keys::kBandHz));
    const auto factor = asBody(entry.decimal(keys::kQ));
    if (!hertz || !factor) {
        return std::unexpected(!hertz ? hertz.error() : factor.error());
    }
    const auto frequency = frequencyOf(*hertz);
    if (!frequency) {
        return std::unexpected(frequency.error());
    }
    const auto quality = core::QFactor::make(*factor);
    if (!quality) {
        return refused(SoundRefusal::OutOfRange);
    }
    return Shape{*frequency, *quality};
}

/// The gain member of a band.
// uses-cert: stamp GOLD 3534-3880-2865-06E1
Parsed<core::EqGain> gainOf(const JsonObject& entry)
{
    const auto db = asBody(entry.decimal(keys::kGainDb));
    if (!db) {
        return std::unexpected(db.error());
    }
    const auto gain = core::EqGain::make(levelFromDb(*db));
    if (!gain) {
        return refused(SoundRefusal::OutOfRange);
    }
    return *gain;
}

/// The type member of a band.
// uses-cert: stamp GOLD A75C-2D7E-8C0F-366A
Parsed<dsp::CurveBandType> typeOf(const JsonObject& entry)
{
    return asBody(entry.text(keys::kType).and_then(
        [](const std::string& word) {
            return wordIndex(words::kBandTypes, word);
        }))
        .transform([](std::size_t at) {
            return static_cast<dsp::CurveBandType>(at);
        });
}

/// One band, every field through its typed factory.
// uses-cert: stamp GOLD C83D-AD8F-7D31-C60A
Parsed<dsp::CurveBand> bandOf(const JsonObject& entry)
{
    const auto type = typeOf(entry);
    if (!type) {
        return std::unexpected(type.error());
    }
    const auto shape = shapeOf(entry);
    if (!shape) {
        return std::unexpected(shape.error());
    }
    return gainOf(entry).transform([&](core::EqGain gain) {
        return dsp::CurveBand{
            *type, shape->frequency, shape->quality, gain};
    });
}

/// The curve of exactly ten bands, or none of them.
// uses-cert: stamp GOLD 22CA-7FDC-6502-380E
Parsed<dsp::EqCurve> curveOf(const JsonArray& list)
{
    if (list.size() != core::kEqStageCount) {
        return std::unexpected(BodyFailure{ApiError::OutOfRange});
    }
    dsp::EqCurve curve = dsp::factoryCurve(dsp::FactoryPreset::Neutral);
    for (std::size_t at = 0; at < list.size(); ++at) {
        const auto band = asBody(list.object(at)).and_then(bandOf);
        if (!band) {
            return std::unexpected(band.error());
        }
        curve = curve.withBand(*core::EqStageIndex::make(
            static_cast<std::uint8_t>(at)), *band);
    }
    return curve;
}

/// The preset the "preset" member names.
// uses-cert: stamp GOLD A90A-9D8E-6975-6842
Parsed<EqualizerChoice> presetOf(const JsonObject& preset)
{
    return refOf<dsp::FactoryPreset, dsp::UserPresetSlotRange>(
        preset, {words::kPresetIds, SoundRefusal::UnknownPreset})
        .transform([](dsp::PresetId id) { return EqualizerChoice{id}; });
}

/// The one of the two that is there; not both, not neither.
// uses-cert: stamp GOLD 9727-A3B8-C3A7-2134
Parsed<EqualizerChoice> onlyOne(const std::optional<JsonObject>& preset,
                                const std::optional<JsonArray>& bands)
{
    if (preset.has_value() == bands.has_value()) {
        return std::unexpected(BodyFailure{
            preset ? ApiError::OutOfRange : ApiError::MissingField});
    }
    if (preset) {
        return presetOf(*preset);
    }
    return curveOf(*bands).transform(
        [](const dsp::EqCurve& curve) { return EqualizerChoice{curve}; });
}

/// The preset or the curve of a body.
// uses-cert: stamp GOLD 45AC-192D-4091-53F8
Parsed<EqualizerChoice> choiceOf(const JsonObject& body)
{
    const auto preset = asBody(optionalOf(body.object(keys::kPreset)));
    const auto bands = asBody(optionalOf(body.array(keys::kBands)));
    if (!preset || !bands) {
        return std::unexpected(!preset ? preset.error() : bands.error());
    }
    return onlyOne(*preset, *bands);
}

/// The slot a save or a delete names.
// uses-cert: stamp GOLD 5441-9491-BD22-8796
Parsed<dsp::UserPresetSlot> writablePresetOf(const JsonObject& body)
{
    return writableSlotOf<dsp::UserPresetSlotRange>(
        body, SoundRefusal::UnknownPreset);
}

/// The slot and the name of a save.
// uses-cert: stamp GOLD 9F0D-0454-C297-F689
Parsed<EqualizerSave> saveOf(const JsonObject& body)
{
    const auto slot = writablePresetOf(body);
    if (!slot) {
        return std::unexpected(slot.error());
    }
    const auto text = asBody(body.text(keys::kName));
    if (!text) {
        return std::unexpected(text.error());
    }
    const auto name = dsp::PresetName::make(*text);
    if (!name) {
        return refused(SoundRefusal::BadName);
    }
    return EqualizerSave{*slot, *name};
}

}  // namespace

// uses-cert: stamp GOLD D3C0-6035-96D2-E069
Parsed<EqualizerChoice> parseEqualizerChoice(std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(choiceOf);
}

// uses-cert: stamp GOLD 84FB-56EB-98AB-87AA
Parsed<EqualizerSave> parseEqualizerSave(std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(saveOf);
}

// uses-cert: stamp GOLD D72A-0C90-442A-CE13
Parsed<dsp::UserPresetSlot> parseEqualizerSlot(std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(writablePresetOf);
}

}  // namespace api
