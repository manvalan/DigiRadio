// uses-cert: stamp-file GOLD 6765-BB4A-DECA-3BDB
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
// uses-cert: stamp GOLD 809B-2E59-39A9-8501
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
// uses-cert: stamp GOLD 08A5-C753-4823-5281
std::expected<UserPresetSlot, ApiError> slotMember(const JsonObject& body)
{
    return body.integer(keys::kSlot).and_then(slotOf);
}

/// The preset of an object.
// uses-cert: stamp GOLD 083C-7F30-87DA-F6DB
std::expected<SoundPresetId, ApiError> idMember(const JsonObject& body)
{
    return body.integer(keys::kId).and_then(SoundPresetId::make);
}

/// The save of an object.
// uses-cert: stamp GOLD 0932-8CEC-A303-F6D3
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
// uses-cert: stamp GOLD BEB2-A1A3-500E-ECDE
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
// uses-cert: stamp GOLD E854-7434-63A6-ABAF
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

// uses-cert: stamp GOLD 5B7B-DAF5-104F-61F5
std::expected<SoundPresetId, ApiError> parsePresetId(std::string_view body)
{
    return JsonReader::parse(body).and_then(idMember);
}

// uses-cert: stamp GOLD E1BE-ACAF-3661-26EB
std::expected<UserPresetSlot, ApiError> parsePresetSlot(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(slotMember);
}

// uses-cert: stamp GOLD 2E96-FA06-DB65-86D9
std::expected<PresetSave, ApiError> parsePresetSave(std::string_view body)
{
    return JsonReader::parse(body).and_then(saveOf);
}

// uses-cert: stamp GOLD 7114-04FF-A8F5-AE79
std::expected<PresetDefaults, ApiError> parsePresetDefaults(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(defaultsOf);
}

}  // namespace api
