// uses-cert: stamp-file GOLD 47B2-FED1-084D-88BF
/// @file
/// The following and signal bodies of the app contract.

#include "api/follow_codec.hpp"

#include <array>
#include <cstddef>

#include "api/antcap_tokens.hpp"
#include "api/fm_audio_keys.hpp"
#include "api/follow_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/tune_keys.hpp"
#include "band_tokens.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// The word of each grade, in the order of SignalGrade.
constexpr std::array kGradeWords{tokens::kGradeNone, tokens::kGradePoor,
                                 tokens::kGradeFair, tokens::kGradeGood,
                                 tokens::kGradeExcellent};

/// The change with the "enabled" of the body, when it states one.
// uses-cert: stamp GOLD E6EF-607B-B360-6608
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
// uses-cert: stamp GOLD C15E-44F8-2BDB-BC2A
std::expected<DabReturnInterval, ApiError> intervalOf(std::int64_t minutes)
{
    return DabReturnInterval::make(core::Delay<svc::minute>{minutes})
        .transform_error(
            [](core::RangeError) { return ApiError::InvalidJson; });
}

/// The change with the "dab_return_min" of the body, when it states one.
// uses-cert: stamp GOLD BC31-0DB9-760E-ED2B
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
// uses-cert: stamp GOLD E5F5-7324-1273-EE88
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
// uses-cert: stamp GOLD 2416-F69B-145B-F2C9
void addHop(JsonBuilder& body, const std::optional<AfHop>& hop)
{
    if (!hop) {
        return;
    }
    body.addSigned(keys::kLastFromKhz, hop->from.value());
    body.addSigned(keys::kLastToKhz, hop->to.value());
}

/// Adds the DAB counters and the return to DAB.
// uses-cert: stamp GOLD 3938-CFE9-2BF6-254F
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
// uses-cert: stamp GOLD 579E-AC8B-AD3D-C262
void addStrength(JsonBuilder& body, const SignalLevels& strength)
{
    if (strength.level) {
        body.addSigned(keys::kLevelDbuv, strength.level->value());
    }
    if (strength.snr) {
        body.addSigned(keys::kSnrDb, strength.snr->value());
    }
}

/// Adds the DAB measures that are known.
// uses-cert: stamp GOLD 6041-8DEB-2489-10C1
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

/// Adds the capacitor and the age of the last tune, null before any.
// uses-cert: stamp GOLD EBA2-96DC-7744-583E
void addTune(JsonBuilder& body, const std::optional<LastTune>& tune)
{
    if (!tune) {
        body.addNull(keys::kAntcap);
        body.addNull(keys::kMsSinceTune);
        return;
    }
    if (tune->antcap) {
        body.addUnsigned(keys::kAntcap, *tune->antcap);
    } else {
        body.addText(keys::kAntcap, tokens::kAntcapAuto);
    }
    body.addUnsigned(keys::kMsSinceTune,
                     static_cast<std::uint64_t>(tune->since.value()));
}

/// The members of the FM audio.
// uses-cert: stamp GOLD CBC9-132A-E1BA-1CBE
JsonBuilder fmAudioObject(const FmAudioView& audio)
{
    const double highCutKhz =
        static_cast<double>(audio.highCut.value()) / kHertzPerKilohertz;
    JsonBuilder object;
    object.addBool(keys::kStereo,
                   JsonBool{audio.mode == FmAudioMode::Stereo});
    object.addSigned(keys::kSeparationPct, audio.separation.value());
    object.addNumber(keys::kHighcutKhz,
                     FormattedNumber{highCutKhz, NumberStyle::OneDecimal});
    object.addSigned(keys::kSoftmuteDb, audio.softMute.value());
    object.addBool(keys::kSettled,
                   JsonBool{audio.settling == FmAudioSettling::Settled});
    return object;
}

/// Adds the FM audio, null when there is none.
// uses-cert: stamp GOLD FDD2-2BE7-74B0-4D59
void addFmAudio(JsonBuilder& body, const std::optional<FmAudioView>& audio)
{
    if (!audio) {
        body.addNull(keys::kFmAudio);
        return;
    }
    body.addObject(keys::kFmAudio, fmAudioObject(*audio));
}

}  // namespace

// uses-cert: stamp GOLD E08E-485E-DC38-98A1
std::expected<AfSettings, ApiError> parseAfSettings(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return settingsOf(*object);
}

// uses-cert: stamp GOLD D8D9-801F-0E6D-AF20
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

// uses-cert: stamp GOLD 9EDA-8EEF-028F-4A67
std::string serializeSignalQuality(const SignalQualityView& signal)
{
    JsonBuilder body;
    body.addText(keys::kBand, tokenOfBand(signal.band));
    body.addBool(keys::kLocked,
                 JsonBool{signal.lock == SignalLock::Locked});
    addStrength(body, signal.strength);
    addDab(body, signal.dab);
    body.addSigned(keys::kQuality, signal.score.quality.value());
    body.addText(keys::kGrade, kGradeWords.at(static_cast<std::size_t>(
                                   signal.score.grade)));
    addTune(body, signal.tune);
    addFmAudio(body, signal.fmAudio);
    return body.str();
}

}  // namespace api
