// uses-cert: stamp-file GOLD 0AA3-C890-89C0-D607
/// @file
/// Fields of a stored station, found by name.

#include "svc/legacy_station_json.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "svc/legacy_station_constants.hpp"
#include "svc/legacy_text.hpp"

namespace svc {

// uses-cert: stamp GOLD A405-C29A-93B3-FD89
LegacyStationJson::LegacyStationJson(std::string_view object) noexcept
    : object_(object)
{
}

// uses-cert: stamp GOLD DBD4-8017-E565-2A00
std::string_view LegacyStationJson::valueOf(
    std::string_view field) const noexcept
{
    const std::size_t found = object_.find(field);
    if (found == std::string_view::npos) {
        return {};
    }
    const std::string_view rest = object_.substr(found + field.size());
    return rest.substr(
        std::min(rest.find_first_not_of(kLegacySpaces), rest.size()));
}

// uses-cert: stamp GOLD 0E0C-BA8B-C6E7-20A1
std::optional<std::string> LegacyStationJson::text(
    std::string_view field) const
{
    const std::string_view value = valueOf(field);
    if (!value.starts_with('"')) {
        return std::nullopt;
    }
    const std::size_t end = value.find('"', 1);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    return unescapeLegacyText(value.substr(1, end - 1));
}

// uses-cert: stamp GOLD 44C3-4DEF-1FB8-B48B
std::optional<std::uint32_t> LegacyStationJson::number(
    std::string_view field) const noexcept
{
    const std::string_view value = valueOf(field);
    std::uint32_t number = 0;
    const auto read =
        std::from_chars(value.data(), value.data() + value.size(), number);
    if (read.ec != std::errc{}) {
        return std::nullopt;
    }
    return number;
}

}  // namespace svc
