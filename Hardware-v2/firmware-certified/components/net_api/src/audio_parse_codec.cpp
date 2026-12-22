// uses-cert: stamp-file GOLD 5399-8042-627E-4DFF
/// @file
/// The audio profile sent by the app, validated as the legacy firmware.

#include "api/api_constants.hpp"
#include "api/audio_codec.hpp"

#include <algorithm>
#include <cmath>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "audio_sources.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// What reading one part of the profile gives.
using Step = std::expected<void, ApiError>;

/// Reads the active source.
// uses-cert: stamp GOLD 6D5F-2AD2-D2A5-35C0
Step readSource(const JsonObject &body, AudioSource &source)
{
    const auto token = body.text(keys::kActiveSource);
    if (!token) {
        return std::unexpected(token.error());
    }
    const auto found = std::ranges::find(kAudioSources, *token,
                                         &AudioSourceToken::token);
    if (found == kAudioSources.end()) {
        return std::unexpected(ApiError::OutOfRange);
    }
    source = found->source;
    return {};
}

/// Reads both channels of the master volume.
// uses-cert: stamp GOLD 4960-C7F9-666C-88EA
Step readMaster(const JsonObject &body, MasterView &master)
{
    const auto object = body.object(keys::kMaster);
    if (!object) {
        return std::unexpected(object.error());
    }
    return readWithin(*object, keys::kLeftDb, kGainDbRange, master.leftDb)
        .and_then([&] {
            return readWithin(*object, keys::kRightDb, kGainDbRange,
                              master.rightDb);
        });
}

/// Reads a centre frequency, dropping its fraction as the legacy does.
// uses-cert: stamp GOLD AC78-95D5-6B13-AE1F
Step readCenter(const JsonObject &object, std::uint32_t &centerHz)
{
    const auto number = object.decimal(keys::kCenterHz);
    if (!number) {
        return std::unexpected(number.error());
    }
    const double whole = std::trunc(*number);
    if (whole < kEqCenterHzRange.min || whole > kEqCenterHzRange.max) {
        return std::unexpected(ApiError::OutOfRange);
    }
    centerHz = static_cast<std::uint32_t>(whole);
    return {};
}

/// Reads one band.
// uses-cert: stamp GOLD 45FE-7AD6-EE06-C985
Step readBand(const JsonObject &object, EqBandView &band)
{
    return readWithin(object, keys::kGainDb, kGainDbRange, band.gainDb)
        .and_then([&] { return readCenter(object, band.centerHz); })
        .and_then([&] {
            return readWithin(object, keys::kQ, kEqQRange, band.q);
        });
}

/// Reads the bands of the list, in order.
// uses-cert: stamp GOLD 688B-94E1-981E-8B95
Step readBands(const JsonArray &list,
               std::array<EqBandView, kEqBandCount> &eq)
{
    Step step;
    for (std::size_t index = 0; index < eq.size() && step; ++index) {
        step = list.object(index).and_then([&](const JsonObject &object) {
            return readBand(object, eq[index]);
        });
    }
    return step;
}

/// Reads the equalizer.
// uses-cert: stamp GOLD BD06-6D00-EB53-998F
Step readEq(const JsonObject &body,
            std::array<EqBandView, kEqBandCount> &eq)
{
    return body.array(keys::kEq).and_then([&eq](const JsonArray &list) {
        return readBands(list, eq);
    });
}

/// Reads one level of the enhancements.
// uses-cert: stamp GOLD 6536-56DA-78AF-B2D4
Step readLevel(const JsonObject &object, std::string_view name,
               std::uint8_t &level)
{
    return integerWithin(object, name, kEnhanceLevelRange)
        .transform([&level](std::int64_t number) {
            level = static_cast<std::uint8_t>(number);
        });
}

/// Reads both levels; an absent object leaves them at zero.
// uses-cert: stamp GOLD 93AB-709B-00B0-BF09
Step readEnhancements(const JsonObject &body, EnhancementsView &levels)
{
    const auto object = body.object(keys::kEnhancements);
    if (!object) {
        return object.error() == ApiError::MissingField
                   ? Step{}
                   : std::unexpected(object.error());
    }
    return readLevel(*object, keys::kStereoLevel, levels.stereoLevel)
        .and_then([&] {
            return readLevel(*object, keys::kBassLevel, levels.bassLevel);
        });
}

/// The whole profile of a body.
// uses-cert: stamp GOLD ED10-EC5B-5256-3377
std::expected<AudioProfileView, ApiError> profileOf(const JsonObject &body)
{
    AudioProfileView profile;
    return readSource(body, profile.source)
        .and_then([&] { return readMaster(body, profile.master); })
        .and_then([&] { return readEq(body, profile.eq); })
        .and_then(
            [&] { return readEnhancements(body, profile.enhancements); })
        .transform([&profile] { return profile; });
}

}  // namespace

// uses-cert: stamp GOLD B1F1-E86E-BC27-4E1A
std::expected<AudioProfileView, ApiError> parseAudioProfile(
    std::string_view body)
{
    return JsonReader::parse(body, kProfileBodyBytes).and_then(profileOf);
}

}  // namespace api
