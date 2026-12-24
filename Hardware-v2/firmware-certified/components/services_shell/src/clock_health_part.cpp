// uses-cert: stamp-file GOLD 9DDF-2768-76A2-443E
/// @file
/// JSON of the member "clock".

#include "svc_shell/clock_health_part.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "boot/json_writer.hpp"
#include "svc_shell/clock_health_constants.hpp"

namespace svc_shell {
namespace {

/// The word of an enum value in its table.
template <std::size_t N, typename Enum>
// uses-cert: stamp GOLD 6317-E973-FB59-D4D2
std::string_view wordOf(const std::array<std::string_view, N>& words,
                        Enum value)
{
    return words[static_cast<std::size_t>(std::to_underlying(value))];
}

/// Source of the time, or null.
// uses-cert: stamp GOLD 4D95-AE61-88CE-972D
void addSource(boot::JsonObjectBuilder& json,
               std::optional<svc::TimeSource> source)
{
    if (!source) {
        json.addLiteral(kClockSourceField, kClockNoValue);
        return;
    }
    json.addText(kClockSourceField, wordOf(kClockSourceWords, *source));
}

/// Age of the time, capped, or null.
// uses-cert: stamp GOLD B0BD-F99D-70BA-FE31
void addAge(boot::JsonObjectBuilder& json,
            std::optional<core::Delay<core::s>> age)
{
    if (!age) {
        json.addLiteral(kClockAgeField, kClockNoValue);
        return;
    }
    const auto shown = std::min(age->value(), kMaxShownAgeSeconds);
    json.addNumber(kClockAgeField, static_cast<std::uint32_t>(shown));
}

/// How the client is and how many invalid times it gave.
// uses-cert: stamp GOLD 1941-6BA5-5C1D-89C7
void addSntp(boot::JsonObjectBuilder& json, const SntpTimeSource& sntp)
{
    json.addText(kClockSntpField, wordOf(kSntpStateWords, sntp.state()));
    json.addNumber(kClockInvalidField,
                   std::min(sntp.invalidCount(), kMaxShownInvalidTimes));
}

}  // namespace

// uses-cert: stamp GOLD EA6F-E076-3000-B484
ClockHealthPart::ClockHealthPart(const svc::IClockView& clock,
                                 const SntpTimeSource& sntp,
                                 const core::IMonotonicClock& time)
    : clock_(clock), sntp_(sntp), time_(time)
{
}

// uses-cert: stamp GOLD 9CC6-CD81-3D73-D061
boot::SectionName ClockHealthPart::name() const
{
    return boot::SectionName::fixed(kClockPartName);
}

// uses-cert: stamp GOLD 1E4F-C58A-8486-2871
std::optional<boot::SectionValue> ClockHealthPart::renderValue() const
{
    const svc::ClockStatus status = clock_.status(time_.now());
    boot::JsonObjectBuilder json;
    json.addText(kClockStateField, wordOf(kClockStateWords, status.state));
    addSource(json, status.source);
    addAge(json, status.age);
    addSntp(json, sntp_);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace svc_shell
