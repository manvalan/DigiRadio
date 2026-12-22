// uses-cert: stamp-file GOLD 132B-1C8F-2981-9789
/// @file
/// The calibration bodies of the app contract.

#include "api/calibration_codec.hpp"

#include <cstdint>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "band_tokens.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// The band of the body, FM when it names none.
// uses-cert: stamp GOLD 3A3B-3849-522B-F478
std::expected<TunerBand, ApiError> bandOf(const JsonObject& body)
{
    const auto token = body.text(keys::kBand);
    if (!token && token.error() == ApiError::MissingField) {
        return TunerBand::Fm;
    }
    if (!token) {
        return std::unexpected(token.error());
    }
    if (token->empty()) {
        return TunerBand::Fm;
    }
    const auto band = bandOfToken(*token);
    if (!band) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *band;
}

/// The antenna setting of the body.
// uses-cert: stamp GOLD EA29-3731-29EE-D08B
std::expected<AntennaCap, ApiError> capOf(const JsonObject& body)
{
    const auto number = integerWithin(body, keys::kAntcap, kAntcapRange);
    if (!number) {
        return std::unexpected(number.error());
    }
    return AntennaCap::make(core::Id<AntennaCapTag>{
                                static_cast<std::uint8_t>(*number)})
        .transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
}

/// The whole calibration of a body.
// uses-cert: stamp GOLD E2FD-49F1-7861-BC14
std::expected<AntennaCalibration, ApiError> calibrationOf(
    const JsonObject& body)
{
    const auto cap = capOf(body);
    if (!cap) {
        return std::unexpected(cap.error());
    }
    return bandOf(body).transform([&cap](TunerBand band) {
        return AntennaCalibration{band, *cap};
    });
}

}  // namespace

// uses-cert: stamp GOLD EBBF-31C9-D19B-4E0A
std::expected<AntennaCalibration, ApiError> parseAntennaCalibration(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(calibrationOf);
}

// uses-cert: stamp GOLD F072-B13A-14EE-58D0
std::string serializeAntennaSaved(const AntennaCalibration& calibration)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kSaved);
    body.addText(keys::kBand, tokenOfBand(calibration.band));
    body.addUnsigned(keys::kAntcap, calibration.cap.value().value());
    return body.str();
}

}  // namespace api
