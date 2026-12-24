// uses-cert: stamp-file GOLD C8C0-1B2E-9806-B894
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
// uses-cert: stamp GOLD 641F-B6EB-49B1-826D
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
// uses-cert: stamp GOLD 11FB-B9B6-26FE-4F4C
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
// uses-cert: stamp GOLD 5BC9-C3C9-F934-7475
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
// uses-cert: stamp GOLD 1F54-F312-9C57-8893
Step readBand(const JsonObject &object, EqBandView &band)
{
    return readWithin(object, keys::kGainDb, kGainDbRange, band.gainDb)
        .and_then([&] { return readCenter(object, band.centerHz); })
        .and_then([&] {
            return readWithin(object, keys::kQ, kEqQRange, band.q);
        });
}

/// Reads the bands of the list, in order.
// uses-cert: stamp GOLD 550F-5E02-4C7E-8B20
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
// uses-cert: stamp GOLD CA9D-36E4-7C4A-B1B1
Step readEq(const JsonObject &body,
            std::array<EqBandView, kEqBandCount> &eq)
{
    return body.array(keys::kEq).and_then([&eq](const JsonArray &list) {
        return readBands(list, eq);
    });
}

/// Reads one level of the enhancements.
// uses-cert: stamp GOLD ADD0-BAA2-D149-7378
Step readLevel(const JsonObject &object, std::string_view name,
               std::uint8_t &level)
{
    return integerWithin(object, name, kEnhanceLevelRange)
        .transform([&level](std::int64_t number) {
            level = static_cast<std::uint8_t>(number);
        });
}

/// Reads both levels; an absent object leaves them at zero.
// uses-cert: stamp GOLD 39E4-4E4E-C534-BDAE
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
// uses-cert: stamp GOLD DDAC-B8B7-0A3A-2DA5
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

// uses-cert: stamp GOLD DAE9-04E7-1804-858B
std::expected<AudioProfileView, ApiError> parseAudioProfile(
    std::string_view body)
{
    return JsonReader::parse(body, kProfileBodyBytes).and_then(profileOf);
}

}  // namespace api
