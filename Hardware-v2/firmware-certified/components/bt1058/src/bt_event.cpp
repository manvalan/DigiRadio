// uses-cert: stamp-file GOLD 9245-DAC1-658B-06B5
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

// uses-cert: stamp GOLD E601-89C8-CE52-98D3
std::string_view trimmed(std::string_view text) noexcept
{
    const std::size_t first = text.find_first_not_of(kTrimChars);
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kTrimChars) - first + 1);
}

// uses-cert: stamp GOLD EDBB-4E87-0ABE-8D25
BtEvent numbered(BtEventKind kind, std::string_view key, std::string_view text)
{
    const auto number = btNumber(text);
    if (!number || (kind == BtEventKind::A2dpStatus &&
                    *number > kA2dpStatusMax)) {
        return kUnknownEvent;
    }
    return BtEvent{kind, std::string(key), std::string(text), *number};
}

// uses-cert: stamp GOLD 6910-5A20-F56F-773A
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

// uses-cert: stamp GOLD A45C-73FD-3256-805F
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
// uses-cert: stamp GOLD 5D8C-09C0-C762-8A25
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

// uses-cert: stamp GOLD 2EBE-C061-90FB-163F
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

// uses-cert: stamp GOLD 808B-A3B8-4CF7-DA1D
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
