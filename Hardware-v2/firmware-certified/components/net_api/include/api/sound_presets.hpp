// uses-cert: stamp-file GOLD 591F-FC35-56A7-D90A
/// @file
/// Port to the sound presets, given by the owners of the bank and the DSP.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/preset_types.hpp"

namespace api {

/// The preset bank. Every call answers within kPortReplyTimeoutMs and never
/// powers the analog section: apply answers AnalogOff with the supply off.
/// NotFound stands for an empty slot.
// uses-cert: stamp GOLD E194-4E19-B825-65F3
class ISoundPresets {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISoundPresets() = default;

    /// The bank. It changes nothing.
    [[nodiscard]] virtual std::expected<PresetBankView, PortFailure> bank()
        const = 0;

    /// Plays with the sound of a preset.
    [[nodiscard]] virtual std::expected<void, PortFailure> apply(
        SoundPresetId id) = 0;

    /// Stores the sound in use in a slot.
    [[nodiscard]] virtual std::expected<void, PortFailure> save(
        UserPresetSlot slot, const PresetName& name) = 0;

    /// Empties a slot.
    [[nodiscard]] virtual std::expected<void, PortFailure> erase(
        UserPresetSlot slot) = 0;

    /// Keeps the defaults.
    [[nodiscard]] virtual std::expected<void, PortFailure> setDefaults(
        const PresetDefaults& defaults) = 0;
};

}  // namespace api
