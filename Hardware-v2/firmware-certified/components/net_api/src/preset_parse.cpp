// uses-cert: stamp-file GOLD 03A5-2428-9567-522E
/// @file
/// Reads the bodies of the preset writes.
#include <cstdint>
#include <utility>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/preset_codec.hpp"

namespace api {
namespace {

/// The slot of a number.
// uses-cert: stamp GOLD 6DA2-C0F0-6525-D94E
std::expected<UserPresetSlot, ApiError> slotOf(std::int64_t number)
{
    if (number < UserSlotRange::kMin || number > UserSlotRange::kMax) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return UserPresetSlot::make(static_cast<std::uint8_t>(number))
        .transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
}

/// The slot member of an object.
// uses-cert: stamp GOLD A70C-EE09-FE24-6022
std::expected<UserPresetSlot, ApiError> slotMember(const JsonObject& body)
{
    return body.integer(keys::kSlot).and_then(slotOf);
}

/// The preset of an object.
// uses-cert: stamp GOLD 9C54-B103-6724-5C3D
std::expected<SoundPresetId, ApiError> idMember(const JsonObject& body)
{
    return body.integer(keys::kId).and_then(SoundPresetId::make);
}

/// The save of an object.
// uses-cert: stamp GOLD FC65-30AE-54D9-88B3
std::expected<PresetSave, ApiError> saveOf(const JsonObject& body)
{
    const auto slot = slotMember(body);
    auto name = body.text(keys::kName).and_then(
        [](const std::string& text) { return PresetName::make(text); });
    if (!slot || !name) {
        return std::unexpected(ApiError::MissingField);
    }
    return PresetSave{*slot, std::move(*name)};
}

/// A default: an id or null.
// uses-cert: stamp GOLD 9E3F-8F85-074D-6515
std::expected<std::optional<SoundPresetId>, ApiError> defaultOf(
    const JsonObject& body, std::string_view key)
{
    const auto number = body.nullableInteger(key);
    if (!number) {
        return std::unexpected(number.error());
    }
    if (!*number) {
        return std::nullopt;
    }
    return SoundPresetId::make(**number);
}

/// Both defaults of an object.
// uses-cert: stamp GOLD DB13-B778-38E5-D8E4
std::expected<PresetDefaults, ApiError> defaultsOf(const JsonObject& body)
{
    const auto radio = defaultOf(body, keys::kRadio);
    const auto stream = defaultOf(body, keys::kStream);
    if (!radio || !stream) {
        return std::unexpected(ApiError::MissingField);
    }
    return PresetDefaults{*radio, *stream};
}

}  // namespace

// uses-cert: stamp GOLD 35D5-F349-E55E-9846
std::expected<SoundPresetId, ApiError> parsePresetId(std::string_view body)
{
    return JsonReader::parse(body).and_then(idMember);
}

// uses-cert: stamp GOLD EC2B-2FA5-38F8-3D5F
std::expected<UserPresetSlot, ApiError> parsePresetSlot(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(slotMember);
}

// uses-cert: stamp GOLD 91CF-2808-E1C5-4326
std::expected<PresetSave, ApiError> parsePresetSave(std::string_view body)
{
    return JsonReader::parse(body).and_then(saveOf);
}

// uses-cert: stamp GOLD FF38-F964-CC08-F80E
std::expected<PresetDefaults, ApiError> parsePresetDefaults(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(defaultsOf);
}

}  // namespace api
