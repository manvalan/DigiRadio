// uses-cert: stamp-file GOLD 8671-CBB2-CB32-0D9D
/// @file
/// The lines of the BT1058 about speakers.

#include "bt1058/bt_speaker_lines.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

namespace {

/// The whole text as a number in the base, or nothing.
// uses-cert: stamp GOLD 82D1-6657-E52B-765D
std::optional<int> numberIn(std::string_view text, int base) noexcept
{
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, value, base);
    if (text.empty() || error != std::errc() || stop != end) {
        return std::nullopt;
    }
    return value;
}

/// Cuts the next field off the text; nothing when no separator is left.
// uses-cert: stamp GOLD B582-327E-03CD-0C32
std::optional<std::string_view> nextField(std::string_view& text) noexcept
{
    const std::size_t end = text.find(kListSeparator);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    const std::string_view field = text.substr(0, end);
    text.remove_prefix(end + 1);
    return field;
}

/// The signal of a field, within the range of a receiver.
// uses-cert: stamp GOLD A3BB-AA01-4CF9-AFBC
std::optional<BtRssi> rssiOf(std::string_view text) noexcept
{
    const auto value = numberIn(text, kDecimalBase);
    if (!value || *value < kBtRssiMin || *value > kBtRssiMax) {
        return std::nullopt;
    }
    return BtRssi(static_cast<BtRssi::Rep>(*value));
}

/// The name, cut at the length the module tells: what follows it is not
/// part of it.
// uses-cert: stamp GOLD 021A-E523-B321-0EBE
std::optional<std::string> nameOf(std::string_view length,
                                  std::string_view rest)
{
    const auto size = numberIn(length, kDecimalBase);
    if (!size || *size < 0) {
        return std::nullopt;
    }
    return std::string(rest.substr(0, static_cast<std::size_t>(*size)));
}

}  // namespace

// uses-cert: stamp GOLD 3B34-A82D-E09C-96D1
std::optional<BtMac> parseBtMac(std::string_view text) noexcept
{
    if (text.size() != kBtMacDigits) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::MacAddressTag::kLength> raw{};
    for (std::uint8_t& byte : raw) {
        const auto value =
            numberIn(text.substr(0, kBtDigitsPerByte), kHexBase);
        if (!value || *value < 0) {
            return std::nullopt;
        }
        byte = static_cast<std::uint8_t>(*value);
        text.remove_prefix(kBtDigitsPerByte);
    }
    return BtMac(raw);
}

// uses-cert: stamp GOLD 15FB-C831-1A7D-8F84
std::string btMacText(const BtMac& mac)
{
    std::string text;
    for (const std::uint8_t byte : mac.bytes()) {
        text += kHexDigits[byte / kHexBase];
        text += kHexDigits[byte % kHexBase];
    }
    return text;
}

// uses-cert: stamp GOLD DEBF-890D-FA1F-ED0A
std::optional<BtScanEntry> parseScanEntry(std::string_view text)
{
    const auto index = nextField(text);
    const auto unused = nextField(text);
    const auto mac = nextField(text).and_then(parseBtMac);
    const auto rssi = nextField(text).and_then(rssiOf);
    const auto length = nextField(text);
    if (!index || !unused || !mac || !rssi || !length) {
        return std::nullopt;
    }
    const auto name = nameOf(*length, text);
    if (!name) {
        return std::nullopt;
    }
    return BtScanEntry{*mac, *rssi, *name};
}

// uses-cert: stamp GOLD 834E-5B4A-F3AB-588D
std::string connectLine(const BtMac& mac)
{
    return kAtConnectPrefix + btMacText(mac) + kBtLineEnd;
}

// uses-cert: stamp GOLD D562-D83C-42AE-3EAE
std::optional<int> pairedIndex(std::string_view text) noexcept
{
    const auto value = nextField(text).and_then(
        [](std::string_view field) { return numberIn(field, kDecimalBase); });
    if (!value || *value < kBtPairedIndexMin || *value > kBtPairedIndexMax) {
        return std::nullopt;
    }
    return value;
}

}  // namespace bt1058
