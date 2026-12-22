// uses-cert: stamp-file GOLD 042F-B8D1-F973-2EFF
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
// uses-cert: stamp GOLD 5EA5-FB17-55EC-EFC9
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
// uses-cert: stamp GOLD 1ADA-4B95-B56D-213E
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
// uses-cert: stamp GOLD DC3B-49A2-12C3-BE4C
std::expected<BtPeerName, ApiError> nameOf(const JsonObject& body)
{
    const auto text = body.text(keys::kName);
    if (!text && text.error() != ApiError::MissingField) {
        return std::unexpected(text.error());
    }
    return BtPeerName::make(text.value_or(std::string()));
}

/// The speaker of an object.
// uses-cert: stamp GOLD 14C6-3B14-C707-6D85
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
// uses-cert: stamp GOLD D98E-0EA3-3654-1E2B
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
// uses-cert: stamp GOLD D830-FC62-CF43-37F2
std::expected<SpeakerMemory, ApiError> memoryOf(const JsonObject& body)
{
    const auto save = body.boolean(keys::kSave);
    if (!save && save.error() != ApiError::MissingField) {
        return std::unexpected(save.error());
    }
    return save.value_or(false) ? SpeakerMemory::Keep : SpeakerMemory::Forget;
}

/// The connection an object asks for.
// uses-cert: stamp GOLD EF51-913D-9536-A683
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
// uses-cert: stamp GOLD 61CC-A5B1-8F7D-7C31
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

// uses-cert: stamp GOLD D3DE-74B2-9928-22F2
std::expected<BtSpeaker, ApiError> parseBtSpeaker(std::string_view body)
{
    return JsonReader::parse(body).and_then(speakerOf);
}

// uses-cert: stamp GOLD FC6F-798B-9004-B9B6
std::expected<BtScanDuration, ApiError> parseBtScan(std::string_view body)
{
    if (body.empty()) {
        return BtScanDuration::standard();
    }
    return JsonReader::parse(body).and_then(durationOf);
}

// uses-cert: stamp GOLD 25A4-FB29-AC3C-EFE5
std::expected<BtConnectRequest, BtConnectError> parseBtConnect(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(BtConnectError::InvalidMac);
    }
    return connectOf(*object);
}

// uses-cert: stamp GOLD 2A81-BBBE-4343-E6C0
std::expected<ReconnectAttempts, ApiError> parseAutoReconnect(
    std::string_view body)
{
    return boundedMember<ReconnectAttempts>(body, keys::kTimes);
}

// uses-cert: stamp GOLD 8DD1-1D41-0A17-B5AA
std::expected<A2dpCodecMask, ApiError> parseCodecMask(std::string_view body)
{
    return boundedMember<A2dpCodecMask>(body, keys::kCodecMask);
}

}  // namespace api
