// uses-cert: stamp-file GOLD 423E-8181-D37D-684C
/// @file
/// The presets there are: the factory ones and the user's. A value, not a
/// store: nothing is kept after a restart.
#pragma once

#include <array>
#include <expected>
#include <optional>

#include "dsp/eq_preset.hpp"

namespace dsp {

/// The factory presets and the slots of the user.
// uses-cert: stamp GOLD 6A8C-940C-A55A-48A9
class PresetBook {
public:
    /// The preset of that name, or UnknownPreset for an empty slot.
    [[nodiscard]] std::expected<EqPreset, PresetError> find(
        const PresetId& id) const;

    /// Puts the preset in a user slot, over what was there; a factory name
    /// is ReadOnlyPreset.
    [[nodiscard]] std::expected<void, PresetError> store(
        const PresetId& id, const EqPreset& preset);

    /// Empties a user slot; a factory name is ReadOnlyPreset.
    [[nodiscard]] std::expected<void, PresetError> clear(const PresetId& id);

private:
    std::array<std::optional<EqPreset>, kUserPresetCount> user_;
};

}  // namespace dsp
