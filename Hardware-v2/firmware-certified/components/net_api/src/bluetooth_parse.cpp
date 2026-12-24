// uses-cert: stamp-file GOLD 27D3-FCA9-C656-AB25
/// @file
/// Reads the bodies of the Bluetooth writes.
#include <array>
#include <cctype>
#include <cstdint>
#include <string>

#include "api/bluetooth_codec.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

/// Values of one hexadecimal digit.
constexpr std::size_t kDigitValues = sizeof(kUpperHexDigits) - 1;

/// The value of a digit, or InvalidJson as the legacy parser said.
// uses-cert: stamp GOLD C7B3-50D1-318C-A905
std::expected<std::uint8_t, ApiError> digitOf(char symbol)
{
    const auto upper = static_cast<char>(
        std::toupper(static_cast<unsigned char>(symbol)));
    const auto value = std::string_view(kUpperHexDigits).find(upper);
    if (value >= kDigitValues) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return static_cast<std::uint8_t>(value);
}

/// The address written as twelve digits.
// uses-cert: stamp GOLD 4984-DA99-C58B-CC5F
std::expected<core::MacAddress, ApiError> macOf(const std::string& text)
{
    std::array<std::uint8_t, core::MacAddressTag::kLength> bytes{};
    if (text.size() != bytes.size() + bytes.size()) {
        return std::unexpected(ApiError::InvalidJson);
    }
    auto next = text.begin();
    for (std::uint8_t& byte : bytes) {
        const auto high = digitOf(*next++);
        const auto low = digitOf(*next++);
        if (!high || !low) {
            return std::unexpected(ApiError::InvalidJson);
        }
        byte = static_cast<std::uint8_t>(*high * kDigitValues + *low);
    }
    return core::MacAddress(bytes);
}

/// The name of a body, empty when it is left out.
// uses-cert: stamp GOLD D0BE-DADD-74BF-F9C5
std::expected<BtPeerName, ApiError> nameOf(const JsonObject& body)
{
    const auto text = body.text(keys::kName);
    if (!text && text.error() != ApiError::MissingField) {
        return std::unexpected(text.error());
    }
    return BtPeerName::make(text.value_or(std::string()));
}

/// The speaker of an object.
// uses-cert: stamp GOLD 1140-84E9-75E4-5978
std::expected<BtSpeaker, ApiError> speakerOf(const JsonObject& body)
{
    const auto mac = body.text(keys::kMac).and_then(macOf);
    if (!mac) {
        return std::unexpected(mac.error());
    }
    const auto name = nameOf(body);
    if (!name) {
        return std::unexpected(name.error());
    }
    return BtSpeaker{*mac, *name};
}

/// The duration of the seconds member of an object.
// uses-cert: stamp GOLD B7F4-2E34-E0DA-5453
std::expected<BtScanDuration, ApiError> durationOf(const JsonObject& body)
{
    const auto seconds = body.integer(keys::kSeconds);
    if (!seconds) {
        if (seconds.error() == ApiError::WrongType) {
            return std::unexpected(seconds.error());
        }
        return BtScanDuration::standard();
    }
    return BtScanDuration::make(core::Delay<core::s>(*seconds))
        .value_or(BtScanDuration::standard());
}

/// Whether the body asks to keep the speaker.
// uses-cert: stamp GOLD EB5F-BC72-76EB-8FFA
std::expected<SpeakerMemory, ApiError> memoryOf(const JsonObject& body)
{
    const auto save = body.boolean(keys::kSave);
    if (!save && save.error() != ApiError::MissingField) {
        return std::unexpected(save.error());
    }
    return save.value_or(false) ? SpeakerMemory::Keep : SpeakerMemory::Forget;
}

/// The connection an object asks for.
// uses-cert: stamp GOLD 5CBF-D706-CB5B-FDA5
std::expected<BtConnectRequest, BtConnectError> connectOf(
    const JsonObject& body)
{
    const auto mac = body.text(keys::kMac).and_then(macOf);
    if (!mac) {
        return std::unexpected(BtConnectError::InvalidMac);
    }
    const auto name = nameOf(body);
    const auto memory = memoryOf(body);
    if (!name || !memory) {
        return std::unexpected(BtConnectError::InvalidMember);
    }
    return BtConnectRequest{*mac, *name, *memory};
}

/// A whole member of a body within the range of a bounded value.
template <typename Value>
// uses-cert: stamp GOLD A37E-19BA-7423-97CF
std::expected<Value, ApiError> boundedMember(std::string_view body,
                                             std::string_view key)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto number = object->integer(key);
    if (!number) {
        return std::unexpected(number.error());
    }
    const auto narrow = static_cast<std::uint8_t>(*number);
    const auto value = Value::make(narrow);
    if (narrow != *number || !value) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *value;
}

}  // namespace

// uses-cert: stamp GOLD C8F4-4716-FC57-904B
std::expected<BtSpeaker, ApiError> parseBtSpeaker(std::string_view body)
{
    return JsonReader::parse(body).and_then(speakerOf);
}

// uses-cert: stamp GOLD E7B9-F916-C193-744A
std::expected<BtScanDuration, ApiError> parseBtScan(std::string_view body)
{
    if (body.empty()) {
        return BtScanDuration::standard();
    }
    return JsonReader::parse(body).and_then(durationOf);
}

// uses-cert: stamp GOLD B2F7-75BB-8F90-003F
std::expected<BtConnectRequest, BtConnectError> parseBtConnect(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(BtConnectError::InvalidMac);
    }
    return connectOf(*object);
}

// uses-cert: stamp GOLD 3B49-34A3-EB0E-F373
std::expected<ReconnectAttempts, ApiError> parseAutoReconnect(
    std::string_view body)
{
    return boundedMember<ReconnectAttempts>(body, keys::kTimes);
}

// uses-cert: stamp GOLD BFDC-23BD-D1B6-88A9
std::expected<A2dpCodecMask, ApiError> parseCodecMask(std::string_view body)
{
    return boundedMember<A2dpCodecMask>(body, keys::kCodecMask);
}

}  // namespace api
