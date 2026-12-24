// uses-cert: stamp-file GOLD 6936-534B-01F4-90B5
/// @file
/// Bodies of the sound preset routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/preset_types.hpp"

namespace api {

/// What a save asks for.
// uses-cert: stamp GOLD A1ED-0461-A272-C86E
struct PresetSave {
    /// Slot to fill.
    UserPresetSlot slot;
    /// Name to give.
    PresetName name;
};

/// The preset of {"id":…}.
[[nodiscard]] std::expected<SoundPresetId, ApiError> parsePresetId(
    std::string_view body);

/// The slot of {"slot":…}.
[[nodiscard]] std::expected<UserPresetSlot, ApiError> parsePresetSlot(
    std::string_view body);

/// The save of {"slot":…,"name":…}.
[[nodiscard]] std::expected<PresetSave, ApiError> parsePresetSave(
    std::string_view body);

/// The defaults of {"radio":…,"stream":…}, each an id or null.
[[nodiscard]] std::expected<PresetDefaults, ApiError> parsePresetDefaults(
    std::string_view body);

/// The list of the legacy firmware.
[[nodiscard]] std::string serializePresetBank(const PresetBankView& bank);

}  // namespace api
