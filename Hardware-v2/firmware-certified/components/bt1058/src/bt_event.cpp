// uses-cert: stamp-file GOLD 863A-B7A9-3C26-CC1C
/// @file
/// Reading of one line of the BT1058.

#include "bt1058/bt_event.hpp"

#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

constexpr BtEvent kUnknownEvent{BtEventKind::Unknown, {}, {}, 0};

// uses-cert: stamp GOLD 1A6B-8280-6445-8041
std::string_view trimmed(std::string_view text) noexcept
{
    const std::size_t first = text.find_first_not_of(kTrimChars);
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kTrimChars) - first + 1);
}

// uses-cert: stamp GOLD EF60-C947-9833-5A04
BtEvent numbered(BtEventKind kind, std::string_view key, std::string_view text)
{
    const auto number = btNumber(text);
    if (!number || (kind == BtEventKind::A2dpStatus &&
                    *number > kA2dpStatusMax)) {
        return kUnknownEvent;
    }
    return BtEvent{kind, std::string(key), std::string(text), *number};
}

// uses-cert: stamp GOLD 5C0C-6917-0E95-B299
BtEvent classify(std::string_view key, std::string_view text)
{
    if (key == kKeyVersion) {
        return BtEvent{BtEventKind::Banner, std::string(key),
                       std::string(text), 0};
    }
    if (key == kKeyDeviceStatus) {
        return numbered(BtEventKind::DeviceStatus, key, text);
    }
    if (key == kKeyA2dpStatus) {
        return numbered(BtEventKind::A2dpStatus, key, text);
    }
    if (key == kKeyPair) {
        return numbered(BtEventKind::Pair, key, text);
    }
    return BtEvent{BtEventKind::Value, std::string(key), std::string(text), 0};
}

// uses-cert: stamp GOLD DEF1-365C-DBEE-799B
BtEvent parseValueLine(std::string_view line)
{
    const std::size_t equals = line.find(kReplyEquals);
    if (line.empty() || line.front() != kReplyPlus ||
        equals == std::string_view::npos) {
        return kUnknownEvent;
    }
    const std::string_view key = trimmed(line.substr(1, equals - 1));
    if (key.empty()) {
        return kUnknownEvent;
    }
    return classify(key, trimmed(line.substr(equals + 1)));
}

/// Whether the line is a key of the remote control of the speaker.
// uses-cert: stamp GOLD 3999-5A50-B05B-791D
bool isRemoteKey(std::string_view line) noexcept
{
    if (line.empty() || line.front() != kReplyPlus) {
        return false;
    }
    const std::string_view key = line.substr(1);
    return key == kKeyRemotePlay || key == kKeyRemotePause ||
           key == kKeyRemoteStop;
}

}  // namespace

// uses-cert: stamp GOLD 4014-2C59-641F-9A65
std::optional<std::uint32_t> btNumber(std::string_view text) noexcept
{
    std::uint32_t value = 0;
    const char* end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, value);
    if (text.empty() || error != std::errc() || stop != end) {
        return std::nullopt;
    }
    return value;
}

// uses-cert: stamp GOLD E349-D4CB-CB32-62AB
BtEvent parseBtLine(std::string_view raw)
{
    const std::string_view line = trimmed(raw);
    if (line == kReplyOk) {
        return BtEvent{BtEventKind::Ok, {}, {}, 0};
    }
    if (line.starts_with(kReplyError)) {
        return BtEvent{BtEventKind::Error, {}, {}, 0};
    }
    if (isRemoteKey(line)) {
        return BtEvent{BtEventKind::Notice, std::string(line.substr(1)), {}, 0};
    }
    return parseValueLine(line);
}

}  // namespace bt1058
