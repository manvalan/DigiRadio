// uses-cert: stamp-file GOLD CFD1-5887-16A4-1BAE
/// @file
/// The preset list of the legacy firmware.
#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/preset_codec.hpp"

namespace api {
namespace {

/// Adds an id, or null.
// uses-cert: stamp GOLD 76E2-ECFE-BC6A-E8ED
void addId(JsonBuilder& body, std::string_view name,
           std::optional<SoundPresetId> id)
{
    if (id) {
        body.addUnsigned(name, id->value());
        return;
    }
    body.addNull(name);
}

/// Adds the members every preset has.
// uses-cert: stamp GOLD ED2C-59B3-3F5E-F4B0
void addPreset(JsonBuilder& item, const SoundPreset& preset)
{
    item.addUnsigned(keys::kId, preset.id.value());
    item.addText(keys::kName, preset.name.text());
    JsonArrayBuilder gains;
    for (const PresetBand& band : preset.eq) {
        gains.addNumber({band.gain.value(), NumberStyle::OneDecimal});
    }
    item.addArray(keys::kEq, gains);
    item.addUnsigned(keys::kStereoLevel, preset.stereo.value());
    item.addUnsigned(keys::kBassLevel, preset.bass.value());
}

/// The factory presets.
// uses-cert: stamp GOLD 923D-E897-D09F-7A76
JsonArrayBuilder factoryList(const PresetBankView& bank)
{
    JsonArrayBuilder list;
    for (const SoundPreset& preset : bank.factory) {
        JsonBuilder item;
        addPreset(item, preset);
        list.addObject(item);
    }
    return list;
}

/// The user slots, an empty one as null.
// uses-cert: stamp GOLD 1F0A-1D4B-B217-0A40
JsonArrayBuilder userList(const PresetBankView& bank)
{
    JsonArrayBuilder list;
    for (std::size_t slot = 0; slot < bank.user.size(); ++slot) {
        const auto& preset = bank.user[slot];
        if (!preset) {
            list.addNull();
            continue;
        }
        JsonBuilder item;
        item.addUnsigned(keys::kSlot, slot);
        addPreset(item, *preset);
        list.addObject(item);
    }
    return list;
}

}  // namespace

// uses-cert: stamp GOLD 637E-3327-515A-4E28
std::string serializePresetBank(const PresetBankView& bank)
{
    JsonBuilder defaults;
    addId(defaults, keys::kRadio, bank.defaults.radio);
    addId(defaults, keys::kStream, bank.defaults.stream);
    JsonBuilder body;
    body.addArray(keys::kFactory, factoryList(bank));
    body.addArray(keys::kUser, userList(bank));
    body.addObject(keys::kDefaults, defaults);
    addId(body, keys::kLast, bank.last);
    return body.str();
}

}  // namespace api
