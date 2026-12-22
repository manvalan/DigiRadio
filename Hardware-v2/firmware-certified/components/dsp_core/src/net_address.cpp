// uses-cert: stamp-file GOLD F940-64B5-1F10-B7DE
/// @file
/// Reading of the client address.

#include "dsp/net_address.hpp"

#include <charconv>
#include <ranges>
#include <system_error>

namespace dsp {

namespace {

/// The number of one part: digits only, at most one byte.
// uses-cert: stamp GOLD ED8C-D50A-E22C-31A9
std::optional<std::uint8_t> octetOf(std::string_view part)
{
    std::uint8_t value = 0;
    const char* const end = part.data() + part.size();
    const auto [stopped, error] = std::from_chars(part.data(), end, value);
    if (error != std::errc{} || stopped != end) {
        return std::nullopt;
    }
    return value;
}

/// The four numbers between the dots.
// uses-cert: stamp GOLD 295D-A9B9-F0C3-B7CB
std::optional<Ipv4Octets> octetsOf(std::string_view text)
{
    Ipv4Octets octets{};
    std::size_t count = 0;
    for (const auto part : std::views::split(text, '.')) {
        const auto value = octetOf({part.begin(), part.end()});
        if (!value || count == octets.size()) {
            return std::nullopt;
        }
        octets[count++] = *value;
    }
    if (count != octets.size()) {
        return std::nullopt;
    }
    return octets;
}

}  // namespace

// uses-cert: stamp GOLD 1277-A293-4ECF-B81E
std::optional<Ipv4Address> parseIpv4(std::string_view text)
{
    const auto octets = octetsOf(text);
    if (!octets || octets->front() == 0
        || octets->front() >= kIpv4FirstMulticast) {
        return std::nullopt;
    }
    return Ipv4Address{*octets};
}

}  // namespace dsp
