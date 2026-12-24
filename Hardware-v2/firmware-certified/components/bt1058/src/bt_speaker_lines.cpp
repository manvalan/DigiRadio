// uses-cert: stamp-file GOLD A4FF-3A37-01EA-974B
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
// uses-cert: stamp GOLD 6FDE-42AC-E39C-3808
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
// uses-cert: stamp GOLD 43BE-60B9-3C05-0126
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
// uses-cert: stamp GOLD F6BF-B8F6-7511-BF96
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
// uses-cert: stamp GOLD 09B7-9A36-744D-A313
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

// uses-cert: stamp GOLD 54BD-8D82-CBD5-875D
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

// uses-cert: stamp GOLD AEEB-C1F3-B9F5-4138
std::string btMacText(const BtMac& mac)
{
    std::string text;
    for (const std::uint8_t byte : mac.bytes()) {
        text += kHexDigits[byte / kHexBase];
        text += kHexDigits[byte % kHexBase];
    }
    return text;
}

// uses-cert: stamp GOLD 3697-12ED-C6DC-7AEF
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

// uses-cert: stamp GOLD 2353-DF8B-D764-6DC3
std::string connectLine(const BtMac& mac)
{
    return kAtConnectPrefix + btMacText(mac) + kBtLineEnd;
}

// uses-cert: stamp GOLD 016B-88BE-0F10-6991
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
