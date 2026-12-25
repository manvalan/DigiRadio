// uses-cert: stamp-file GOLD 850C-6D62-6AC4-971B
/// @file
/// The equalizer as the app reads it.

#include <cstddef>
#include <cstdint>

#include "api/equalizer_codec.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/sound_v6_keys.hpp"
#include "core/profile_ranges.hpp"
#include "mixer_json.hpp"
#include "sound_refs.hpp"

namespace api {

namespace {

/// The ten bands, from the lowest stage.
// uses-cert: stamp GOLD 7B6F-3135-A5EA-7D31
JsonArrayBuilder bandList(const dsp::EqCurve& curve)
{
    JsonArrayBuilder list;
    for (const dsp::CurveBand& band : curve.bands()) {
        JsonBuilder entry;
        entry.addText(keys::kType,
            words::kBandTypes[static_cast<std::size_t>(band.type)]);
        entry.addUnsigned(keys::kBandHz,
            static_cast<std::uint64_t>(band.frequency.value().value()));
        entry.addNumber(keys::kQ,
            {band.quality.value().value() / core::kQStepsPerUnit,
             NumberStyle::General});
        entry.addNumber(keys::kGainDb, tenthsInDb(band.gain.value()));
        list.addObject(entry);
    }
    return list;
}

/// The factory presets, with the names the app shows.
// uses-cert: stamp GOLD 87B4-0DE4-5CB3-B38F
JsonArrayBuilder factoryList()
{
    JsonArrayBuilder list;
    for (std::size_t at = 0; at < words::kPresetIds.size(); ++at) {
        JsonBuilder entry;
        entry.addText(keys::kId, words::kPresetIds[at]);
        entry.addText(keys::kName, words::kPresetNames[at]);
        list.addObject(entry);
    }
    return list;
}

/// The slots of the user; only a used one has a name.
// uses-cert: stamp GOLD 1D60-0E6A-C15F-43DA
JsonArrayBuilder userList(const EqualizerView& view)
{
    JsonArrayBuilder list;
    std::uint64_t slot = dsp::UserPresetSlotRange::kMin;
    for (const auto& name : view.user) {
        JsonBuilder entry;
        entry.addUnsigned(keys::kSlot, slot++);
        entry.addBool(keys::kUsed, {name.has_value()});
        if (name) {
            entry.addText(keys::kName, name->view());
        }
        list.addObject(entry);
    }
    return list;
}

}  // namespace

// uses-cert: stamp GOLD E2A9-DBC9-D10E-DEA1
std::string serializeEqualizer(const EqualizerView& view)
{
    JsonBuilder body;
    body.addObject(keys::kActive, refBody(view.active, words::kPresetIds));
    body.addArray(keys::kBands, bandList(view.curve));
    body.addNumber(keys::kBoostDb, tenthsInDb(view.boost.value()));
    body.addArray(keys::kFactory, factoryList());
    body.addArray(keys::kUser, userList(view));
    return body.str();
}

}  // namespace api
