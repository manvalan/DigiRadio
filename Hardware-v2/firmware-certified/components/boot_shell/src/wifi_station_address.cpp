// uses-cert: stamp-file GOLD 621F-4583-ED07-56BC
/// @file
/// Parses the dotted address of the station.

#include "boot_shell/wifi_station_address.hpp"

#include <array>
#include <charconv>
#include <string_view>

namespace boot_shell {

namespace {

/// Reads the first byte of the text and drops it, with the dot after it
/// when another byte has to follow.
// uses-cert: stamp GOLD B717-7EE8-5927-2D99
std::optional<std::uint8_t> takeByte(std::string_view& rest,
                                     std::size_t following)
{
    std::uint8_t byte = 0;
    const char* end = rest.data() + rest.size();
    const auto read = std::from_chars(rest.data(), end, byte);
    if (read.ec != std::errc()) {
        return std::nullopt;
    }
    rest.remove_prefix(static_cast<std::size_t>(read.ptr - rest.data()));
    if (following == 0) {
        return rest.empty() ? std::optional(byte) : std::nullopt;
    }
    if (!rest.starts_with('.')) {
        return std::nullopt;
    }
    rest.remove_prefix(1);
    return byte;
}

/// The address written by four decimal bytes between dots.
// uses-cert: stamp GOLD DC8C-D167-57CD-7C57
std::optional<core::Ipv4Address> parsedAddress(std::string_view text)
{
    std::array<std::uint8_t, core::Ipv4Tag::kLength> raw{};
    for (std::size_t index = 0; index < raw.size(); ++index) {
        const auto byte = takeByte(text, raw.size() - index - 1);
        if (!byte) {
            return std::nullopt;
        }
        raw[index] = *byte;
    }
    return core::Ipv4Address{raw};
}

}  // namespace

std::expected<std::optional<core::Ipv4Address>, api::PortFailure>
// uses-cert: stamp GOLD 7784-5C12-39EA-A954
WifiStationAddress::address() const
{
    const std::string text = station_.ipAddress();
    if (text.empty()) {
        return std::nullopt;
    }
    const auto address = parsedAddress(text);
    if (!address) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return address;
}

}  // namespace boot_shell
