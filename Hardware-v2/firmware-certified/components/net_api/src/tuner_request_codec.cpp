// uses-cert: stamp-file GOLD 2BE1-76AD-7889-7D5B
/// @file
/// The tune, play and seek requests, validated as the legacy firmware.

#include "api/tuner_codec.hpp"

#include "api/antcap_tokens.hpp"
#include "api/api_constants.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// The antenna capacitor the body asks for: "saved", a step, or automatic
/// when the member is absent or unusable.
// uses-cert: stamp GOLD 4A7F-A441-142E-ED70
AntennaChoice antennaOf(const JsonObject &body)
{
    const auto word = body.text(keys::kAntcap);
    if (word && *word == tokens::kAntcapSaved) {
        return AntennaChoice::saved();
    }
    const auto number = integerWithin(body, keys::kAntcap, kAntcapRange);
    if (!number) {
        return AntennaChoice::automatic();
    }
    return AntennaChoice::fixed(static_cast<std::uint8_t>(*number));
}

/// An FM tune request.
// uses-cert: stamp GOLD F7E6-F555-497E-1FA4
std::expected<TuneRequest, ApiError> fmTune(const JsonObject &body)
{
    return integerWithin(body, keys::kFrequencyKhz, kFmKhzRange)
        .transform([&body](std::int64_t khz) {
            return TuneRequest{TunerBand::Fm,
                               static_cast<std::uint32_t>(khz), 0,
                               antennaOf(body)};
        });
}

/// A DAB tune request.
// uses-cert: stamp GOLD 3C58-9A59-DE61-455D
std::expected<TuneRequest, ApiError> dabTune(const JsonObject &body)
{
    return integerWithin(body, keys::kFreqIndex, kDabIndexRange)
        .transform([&body](std::int64_t index) {
            return TuneRequest{TunerBand::Dab, 0,
                               static_cast<std::uint8_t>(index),
                               antennaOf(body)};
        });
}

/// The request of the band the body names.
// uses-cert: stamp GOLD 022B-EC5B-CFBE-1218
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
// uses-cert: stamp GOLD 50EE-9218-460B-7132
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
// uses-cert: stamp GOLD 7318-3705-EFF4-20B0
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

// uses-cert: stamp GOLD 1DE2-30CA-D472-E250
std::expected<TuneRequest, ApiError> parseTuneRequest(std::string_view body)
{
    return JsonReader::parse(body).and_then(tuneOf);
}

// uses-cert: stamp GOLD A027-3413-8667-41DB
std::expected<PlayRequest, ApiError> parsePlayRequest(std::string_view body)
{
    return JsonReader::parse(body).and_then(playOf);
}

// uses-cert: stamp GOLD 2D44-537F-D63A-500B
std::expected<SeekDirection, ApiError> parseSeekRequest(std::string_view body)
{
    if (body.find(kObjectOpen) == std::string_view::npos) {
        return SeekDirection::Up;
    }
    return JsonReader::parse(body).and_then(directionOf);
}

}  // namespace api
