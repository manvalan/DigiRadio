// uses-cert: stamp-file GOLD AD22-264E-81E8-35AA
/// @file
/// The checks of the preset ids and names.
#include <algorithm>

#include "api/preset_types.hpp"
#include "api/sound_constants.hpp"

namespace api {
namespace {

/// True for a byte a name may hold.
// uses-cert: stamp GOLD 11A4-F564-5EBD-3DA7
bool isNameByte(char symbol)
{
    const auto byte = static_cast<unsigned char>(symbol);
    return byte >= static_cast<unsigned char>(kFirstPrintable) &&
           symbol != kDeleteCharacter && symbol != kQuote &&
           symbol != kEscape;
}

/// True for the number of a factory or of a user preset.
// uses-cert: stamp GOLD BC43-F49C-32B3-B636
bool isPresetNumber(std::int64_t value)
{
    const std::int64_t slot = value - kFirstUserPresetId;
    const bool factory = value >= 0 && value < kFactoryPresets;
    return factory ||
           (slot >= 0 && slot < static_cast<std::int64_t>(kUserPresetSlots));
}

}  // namespace

// uses-cert: stamp GOLD A573-2E33-E13F-5764
std::expected<SoundPresetId, ApiError> SoundPresetId::make(
    std::int64_t value)
{
    if (!isPresetNumber(value)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return SoundPresetId(static_cast<std::uint8_t>(value));
}

// uses-cert: stamp GOLD CB03-BA84-31D5-E93D
std::expected<PresetName, ApiError> PresetName::make(std::string_view text)
{
    if (text.empty() || text.size() > kMaxPresetNameBytes ||
        !std::ranges::all_of(text, isNameByte)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return PresetName(std::string(text));
}

}  // namespace api
