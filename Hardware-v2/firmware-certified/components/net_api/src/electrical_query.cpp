// uses-cert: stamp-file GOLD 7469-BF13-100A-4B7F
/// @file
/// Reads the query of the electrical route.

#include "api/electrical_query.hpp"

#include <charconv>
#include <cstddef>
#include <system_error>

#include "api/electrical_query_constants.hpp"

namespace api {

namespace {

/// The minute written in the text; nothing when it is not one.
// uses-cert: stamp GOLD B981-ED1B-CF7E-1915
std::optional<power::UptimeMinute> minuteOf(std::string_view text) noexcept
{
    power::UptimeMinute::Rep minute = 0;
    const char* const end = text.data() + text.size();
    const auto read = std::from_chars(text.data(), end, minute);
    if (text.empty() || read.ec != std::errc{} || read.ptr != end) {
        return std::nullopt;
    }
    return power::UptimeMinute{minute};
}

/// Puts one "name=value" in the query; false when its value is refused.
// uses-cert: stamp GOLD 580C-3179-77B4-EFF2
bool apply(ElectricalQuery& query, std::string_view pair) noexcept
{
    const std::size_t equals = pair.find(kPairValue);
    const std::string_view name = pair.substr(0, equals);
    const std::string_view value = equals == std::string_view::npos
        ? std::string_view{}
        : pair.substr(equals + 1);
    if (name == kHistoryName) {
        query.history = value == kYes ? HistoryAsk::With
                                      : HistoryAsk::Without;
        return value == kYes || value == kNo;
    }
    if (name != kFromName) {
        return true;
    }
    const auto from = minuteOf(value);
    query.from = from.value_or(query.from);
    return from.has_value();
}

}  // namespace

// uses-cert: stamp GOLD CF0A-959B-CCC5-B63E
std::optional<ElectricalQuery> parseElectricalQuery(
    std::string_view text) noexcept
{
    ElectricalQuery query;
    while (!text.empty()) {
        const std::size_t end = text.find(kPairEnd);
        if (!apply(query, text.substr(0, end))) {
            return std::nullopt;
        }
        text = end == std::string_view::npos ? std::string_view{}
                                             : text.substr(end + 1);
    }
    return query;
}

}  // namespace api
