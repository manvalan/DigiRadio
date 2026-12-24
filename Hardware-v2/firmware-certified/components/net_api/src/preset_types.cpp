// uses-cert: stamp-file GOLD 7697-C627-611F-2A1D
/// @file
/// The checks of the preset ids and names.
#include <algorithm>

#include "api/preset_types.hpp"
#include "api/sound_constants.hpp"

namespace api {
namespace {

/// True for a byte a name may hold.
// uses-cert: stamp GOLD 12CC-7656-60A4-5374
bool isNameByte(char symbol)
{
    const auto byte = static_cast<unsigned char>(symbol);
    return byte >= static_cast<unsigned char>(kFirstPrintable) &&
           symbol != kDeleteCharacter && symbol != kQuote &&
           symbol != kEscape;
}

/// True for the number of a factory or of a user preset.
// uses-cert: stamp GOLD 33E0-D197-1220-C331
bool isPresetNumber(std::int64_t value)
{
    const std::int64_t slot = value - kFirstUserPresetId;
    const bool factory = value >= 0 && value < kFactoryPresets;
    return factory ||
           (slot >= 0 && slot < static_cast<std::int64_t>(kUserPresetSlots));
}

}  // namespace

// uses-cert: stamp GOLD F2A8-529B-ADBF-3915
std::expected<SoundPresetId, ApiError> SoundPresetId::make(
    std::int64_t value)
{
    if (!isPresetNumber(value)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return SoundPresetId(static_cast<std::uint8_t>(value));
}

// uses-cert: stamp GOLD 6655-AEA5-59C0-DA3A
std::expected<PresetName, ApiError> PresetName::make(std::string_view text)
{
    if (text.empty() || text.size() > kMaxPresetNameBytes ||
        !std::ranges::all_of(text, isNameByte)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return PresetName(std::string(text));
}

}  // namespace api
