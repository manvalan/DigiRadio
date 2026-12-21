// uses-cert: stamp-file GOLD EF5D-2259-A8F7-EE9A
/// @file
/// The tune, play and seek requests, validated as the legacy firmware.

#include "api/tuner_codec.hpp"

#include "api/api_constants.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// The antenna override, when the member is a usable one.
// uses-cert: stamp GOLD 441A-08AB-96CE-2900
std::optional<std::uint8_t> antCapOf(const JsonObject &body)
{
    const auto number = integerWithin(body, keys::kAntcap, kAntcapRange);
    if (!number) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(*number);
}

/// An FM tune request.
// uses-cert: stamp GOLD 96D1-E027-31A9-0A21
std::expected<TuneRequest, ApiError> fmTune(const JsonObject &body)
{
    return integerWithin(body, keys::kFrequencyKhz, kFmKhzRange)
        .transform([&body](std::int64_t khz) {
            return TuneRequest{TunerBand::Fm,
                               static_cast<std::uint32_t>(khz), 0,
                               antCapOf(body)};
        });
}

/// A DAB tune request.
// uses-cert: stamp GOLD 89BF-C2E1-8E3F-B382
std::expected<TuneRequest, ApiError> dabTune(const JsonObject &body)
{
    return integerWithin(body, keys::kFreqIndex, kDabIndexRange)
        .transform([&body](std::int64_t index) {
            return TuneRequest{TunerBand::Dab, 0,
                               static_cast<std::uint8_t>(index),
                               antCapOf(body)};
        });
}

/// The request of the band the body names.
// uses-cert: stamp GOLD 4CD0-DC47-E0CD-AC4F
std::expected<TuneRequest, ApiError> tuneOf(const JsonObject &body)
{
    const auto band = body.text(keys::kBand);
    if (!band) {
        return std::unexpected(band.error());
    }
    if (*band == tokens::kBandFm) {
        return fmTune(body);
    }
    if (*band == tokens::kBandDab) {
        return dabTune(body);
    }
    return std::unexpected(band->empty() ? ApiError::MissingField
                                         : ApiError::InvalidJson);
}

/// The two identifiers of a play request.
// uses-cert: stamp GOLD 23DB-9809-6D4E-96FE
std::expected<PlayRequest, ApiError> playOf(const JsonObject &body)
{
    const auto service = integerWithin(body, keys::kServiceId, kDabIdRange);
    if (!service) {
        return std::unexpected(service.error());
    }
    return integerWithin(body, keys::kComponentId, kDabIdRange)
        .transform([&service](std::int64_t component) {
            return PlayRequest{static_cast<std::uint32_t>(*service),
                               static_cast<std::uint32_t>(component)};
        });
}

/// The direction the body asks for, up when it asks for none.
// uses-cert: stamp GOLD D486-BC11-6754-32FC
std::expected<SeekDirection, ApiError> directionOf(const JsonObject &body)
{
    const std::string direction =
        body.text(keys::kDirection).value_or(std::string());
    if (direction.empty() || direction == tokens::kSeekUp) {
        return SeekDirection::Up;
    }
    if (direction == tokens::kSeekDown) {
        return SeekDirection::Down;
    }
    return std::unexpected(ApiError::InvalidJson);
}

}  // namespace

// uses-cert: stamp GOLD EAC1-F01E-A86E-AD1E
std::expected<TuneRequest, ApiError> parseTuneRequest(std::string_view body)
{
    return JsonReader::parse(body).and_then(tuneOf);
}

// uses-cert: stamp GOLD 0A86-7E1F-21D5-B2A0
std::expected<PlayRequest, ApiError> parsePlayRequest(std::string_view body)
{
    return JsonReader::parse(body).and_then(playOf);
}

// uses-cert: stamp GOLD 0A1A-F627-D8B1-BB75
std::expected<SeekDirection, ApiError> parseSeekRequest(std::string_view body)
{
    if (body.find(kObjectOpen) == std::string_view::npos) {
        return SeekDirection::Up;
    }
    return JsonReader::parse(body).and_then(directionOf);
}

}  // namespace api
