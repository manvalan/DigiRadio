// uses-cert: stamp-file GOLD F5AC-E165-1576-DA39
/// @file
/// The preset list of the legacy firmware.
#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/preset_codec.hpp"

namespace api {
namespace {

/// Adds an id, or null.
// uses-cert: stamp GOLD BDF8-4A1F-D240-C442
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
// uses-cert: stamp GOLD E789-2F26-10C8-34BD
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
// uses-cert: stamp GOLD 272C-C2EC-68F4-5FDC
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
// uses-cert: stamp GOLD CA53-65B4-9CBC-0026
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

// uses-cert: stamp GOLD 2894-7C33-ADED-1004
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
