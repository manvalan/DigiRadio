// uses-cert: stamp-file GOLD DBEA-3B82-FDC8-CD05
/// @file
/// The JSON of service following.

#include "api/af_codec.hpp"

#include <cstdint>

#include "api/api_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// What reading one member gives.
using Step = std::expected<void, ApiError>;

/// Nothing when the member is absent, otherwise the failure.
// uses-cert: stamp GOLD 7C43-0AF8-3650-11C3
Step absentOr(ApiError error)
{
    if (error == ApiError::MissingField) {
        return {};
    }
    return std::unexpected(error);
}

/// Reads whether following is wanted, when the body says.
// uses-cert: stamp GOLD 6F15-6E62-F74F-0968
Step readEnabled(const JsonObject& body, radio::AfChange& change)
{
    const auto enabled = body.boolean(keys::kEnabled);
    if (!enabled) {
        return absentOr(enabled.error());
    }
    change.follow =
        *enabled ? radio::AfFollow::Enabled : radio::AfFollow::Disabled;
    return {};
}

/// Reads the minutes between the returns, when the body says.
// uses-cert: stamp GOLD 0832-B518-E81E-297D
Step readReturn(const JsonObject& body, radio::AfChange& change)
{
    const auto minutes =
        integerWithin(body, keys::kDabReturnMin, kDabReturnMinutesRange);
    if (!minutes) {
        return absentOr(minutes.error());
    }
    change.back = radio::DabReturnInterval::make(
                      static_cast<std::uint32_t>(*minutes))
                      .value();
    return {};
}

/// The change of a body that names at least one setting.
// uses-cert: stamp GOLD FA1E-3EA3-E50E-DDA9
std::expected<radio::AfChange, ApiError> changeOf(const JsonObject& body)
{
    radio::AfChange change;
    const Step read = readEnabled(body, change).and_then([&] {
        return readReturn(body, change);
    });
    if (!read) {
        return std::unexpected(read.error());
    }
    if (!change.follow && !change.back) {
        return std::unexpected(ApiError::MissingField);
    }
    return change;
}

/// The counters and the last change of FM frequency.
// uses-cert: stamp GOLD 6218-842D-758E-5824
void addFm(JsonBuilder& object, const radio::AfStats& stats)
{
    object.addUnsigned(keys::kHunts, stats.counters.hunts);
    object.addUnsigned(keys::kSwitches, stats.counters.switches);
    if (stats.last) {
        object.addUnsigned(keys::kLastFromKhz,
                           stats.last->from.frequency().value());
        object.addUnsigned(keys::kLastToKhz,
                           stats.last->to.frequency().value());
    }
}

/// The counters of DAB and the return to it.
// uses-cert: stamp GOLD D350-DE1F-FB86-DCEB
void addDab(JsonBuilder& object, const AfFollowView& view)
{
    const radio::AfCounters& counters = view.stats.counters;
    object.addUnsigned(keys::kDabHunts, counters.dabHunts);
    object.addUnsigned(keys::kDabSwitches, counters.dabSwitches);
    object.addUnsigned(keys::kDabReturnMin, view.settings.back.minutes());
    object.addBool(keys::kOnFmFallback,
                   {view.stats.fallback == radio::FallbackState::OnFmFallback});
    object.addUnsigned(keys::kDabReturns, counters.dabReturns);
}

}  // namespace

// uses-cert: stamp GOLD A172-CDFA-0B41-AB94
std::expected<radio::AfChange, ApiError> parseAfChange(std::string_view body)
{
    return JsonReader::parse(body).and_then(changeOf);
}

// uses-cert: stamp GOLD DF9C-886D-14D9-9B08
std::string serializeAfFollow(const AfFollowView& view)
{
    JsonBuilder object;
    object.addBool(keys::kEnabled,
                   {view.settings.follow == radio::AfFollow::Enabled});
    addFm(object, view.stats);
    addDab(object, view);
    return object.str();
}

}  // namespace api
