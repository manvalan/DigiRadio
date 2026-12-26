// uses-cert: stamp-file GOLD E934-DBDF-1F3B-681A
/// @file
/// The presets there are.

#include "dsp/preset_book.hpp"

#include <variant>

#include "dsp/factory_presets.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3EB7-3290-B886-3D8B
std::expected<EqPreset, PresetError> PresetBook::find(
    const PresetId& id) const
{
    if (const auto* factory = std::get_if<FactoryPreset>(&id)) {
        return factoryPreset(*factory);
    }
    const auto& kept = user_[std::get_if<UserPresetSlot>(&id)->value()];
    if (!kept) {
        return std::unexpected(PresetError::UnknownPreset);
    }
    return *kept;
}

// uses-cert: stamp GOLD 9E49-BE5A-FDAC-5BA7
std::expected<void, PresetError> PresetBook::store(const PresetId& id,
                                                   const EqPreset& preset)
{
    const auto* slot = std::get_if<UserPresetSlot>(&id);
    if (slot == nullptr) {
        return std::unexpected(PresetError::ReadOnlyPreset);
    }
    user_[slot->value()] = preset;
    return {};
}

// uses-cert: stamp GOLD 7FBF-EED9-86E5-20E4
std::expected<void, PresetError> PresetBook::clear(const PresetId& id)
{
    const auto* slot = std::get_if<UserPresetSlot>(&id);
    if (slot == nullptr) {
        return std::unexpected(PresetError::ReadOnlyPreset);
    }
    user_[slot->value()].reset();
    return {};
}

}  // namespace dsp
