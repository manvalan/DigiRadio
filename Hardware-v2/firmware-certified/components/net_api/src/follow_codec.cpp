// uses-cert: stamp-file GOLD C136-E802-209E-2367
/// @file
/// The following and signal bodies of the app contract.

#include "api/follow_codec.hpp"

#include <array>
#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// The word of each grade, in the order of SignalGrade.
constexpr std::array kGradeWords{tokens::kGradeNone, tokens::kGradePoor,
                                 tokens::kGradeFair, tokens::kGradeGood,
                                 tokens::kGradeExcellent};

/// The change with the "enabled" of the body, when it states one.
// uses-cert: stamp GOLD BBB1-402D-8E18-45B0
std::expected<AfSettings, ApiError> withFollow(const JsonObject& body,
                                               AfSettings settings)
{
    const auto enabled = body.boolean(keys::kEnabled);
    if (!enabled && enabled.error() == ApiError::MissingField) {
        return settings;
    }
    if (!enabled) {
        return std::unexpected(ApiError::InvalidJson);
    }
    settings.follow = *enabled ? AfFollow::Enabled : AfFollow::Disabled;
    return settings;
}

/// The interval of a number of minutes; InvalidJson outside its range.
// uses-cert: stamp GOLD 695B-4502-90C5-147A
std::expected<DabReturnInterval, ApiError> intervalOf(std::int64_t minutes)
{
    return DabReturnInterval::make(core::Delay<svc::minute>{minutes})
        .transform_error(
            [](core::RangeError) { return ApiError::InvalidJson; });
}

/// The change with the "dab_return_min" of the body, when it states one.
// uses-cert: stamp GOLD 6594-7620-68E4-C323
std::expected<AfSettings, ApiError> withReturn(const JsonObject& body,
                                               AfSettings settings)
{
    const auto minutes = body.integer(keys::kDabReturnMin);
    if (!minutes && minutes.error() == ApiError::MissingField) {
        return settings;
    }
    if (!minutes) {
        return std::unexpected(ApiError::InvalidJson);
    }
    const auto interval = intervalOf(*minutes);
    if (!interval) {
        return std::unexpected(interval.error());
    }
    settings.dabReturn = *interval;
    return settings;
}

/// The whole change of a body that must hold one.
// uses-cert: stamp GOLD 2AEF-2055-7C7E-2E44
std::expected<AfSettings, ApiError> settingsOf(const JsonObject& body)
{
    auto settings = withFollow(body, {}).and_then(
        [&body](AfSettings read) { return withReturn(body, read); });
    if (settings && !settings->follow && !settings->dabReturn) {
        return std::unexpected(ApiError::MissingField);
    }
    return settings;
}

/// Adds the last change of frequency, both ends or none.
// uses-cert: stamp GOLD A108-587F-3D1B-40EF
void addHop(JsonBuilder& body, const std::optional<AfHop>& hop)
{
    if (!hop) {
        return;
    }
    body.addSigned(keys::kLastFromKhz, hop->from.value());
    body.addSigned(keys::kLastToKhz, hop->to.value());
}

/// Adds the DAB counters and the return to DAB.
// uses-cert: stamp GOLD 66A0-EDFE-087D-7EA9
void addDabSide(JsonBuilder& body, const AfStatsView& stats)
{
    body.addUnsigned(keys::kDabHunts, stats.dab.hunts);
    body.addUnsigned(keys::kDabSwitches, stats.dab.switches);
    body.addSigned(keys::kDabReturnMin,
                   stats.back.interval.value().value());
    body.addBool(keys::kOnFmFallback,
                 JsonBool{stats.back.fallback == FmFallback::OnFm});
    body.addUnsigned(keys::kDabReturns, stats.back.returns);
}

/// Adds the level and the noise ratio that are known.
// uses-cert: stamp GOLD BEBB-5F8A-E6D9-6F11
void addStrength(JsonBuilder& body, const SignalQualityView& signal)
{
    if (signal.level) {
        body.addSigned(keys::kLevelDbuv, signal.level->value());
    }
    if (signal.snr) {
        body.addSigned(keys::kSnrDb, signal.snr->value());
    }
}

/// Adds the DAB measures that are known.
// uses-cert: stamp GOLD E978-5494-4EB7-9043
void addDab(JsonBuilder& body, const DabReception& dab)
{
    if (dab.ficQuality) {
        body.addSigned(keys::kFicQuality, dab.ficQuality->value());
    }
    if (dab.fibErrors) {
        body.addUnsigned(keys::kFibErrors, *dab.fibErrors);
    }
    if (dab.fic) {
        body.addBool(keys::kFicErrors,
                     JsonBool{*dab.fic == FicState::Unreadable});
    }
}

}  // namespace

// uses-cert: stamp GOLD DE6E-C24F-2A11-171B
std::expected<AfSettings, ApiError> parseAfSettings(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return settingsOf(*object);
}

// uses-cert: stamp GOLD BC86-8572-6C7B-88B2
std::string serializeAfStats(const AfStatsView& stats)
{
    JsonBuilder body;
    body.addBool(keys::kEnabled,
                 JsonBool{stats.follow == AfFollow::Enabled});
    body.addUnsigned(keys::kHunts, stats.fm.hunts);
    body.addUnsigned(keys::kSwitches, stats.fm.switches);
    addHop(body, stats.last);
    addDabSide(body, stats);
    return body.str();
}

// uses-cert: stamp GOLD 194E-75C4-C5FF-6E9E
std::string serializeSignalQuality(const SignalQualityView& signal)
{
    JsonBuilder body;
    body.addText(keys::kBand, signal.band == TunerBand::Fm ? tokens::kBandFm
                                                           : tokens::kBandDab);
    body.addBool(keys::kLocked,
                 JsonBool{signal.lock == SignalLock::Locked});
    addStrength(body, signal);
    addDab(body, signal.dab);
    body.addSigned(keys::kQuality, signal.quality.value());
    body.addText(keys::kGrade,
                 kGradeWords.at(static_cast<std::size_t>(signal.grade)));
    return body.str();
}

}  // namespace api
