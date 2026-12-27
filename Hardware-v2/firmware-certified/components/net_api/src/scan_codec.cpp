// uses-cert: stamp-file GOLD A9A9-D56B-89E6-2E97
/// @file
/// The scan requests, validated as the legacy firmware, and their answers.

#include "api/scan_codec.hpp"

#include <cstdint>
#include <utility>

#include "api/api_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/scan_keys.hpp"
#include "band_tokens.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// The request with the steps of its band.
// uses-cert: stamp GOLD C9E3-56C6-3C12-4D33
ScanRequest defaultRequest(TunerBand band)
{
    ScanRequest request{.band = band, .name = {}};
    if (band == TunerBand::Dab) {
        request.maxSteps = ScanSteps::fixed(
            core::Id<ScanStepsTag>{kDefaultDabScanSteps});
    }
    return request;
}

/// The request of the band the body names.
// uses-cert: stamp GOLD 3802-E4AC-A8B6-1CE8
std::expected<ScanRequest, ApiError> bandRequest(const JsonObject& body)
{
    const auto token = body.text(keys::kBand);
    if (!token) {
        return std::unexpected(token.error());
    }
    const auto band = bandOfToken(*token);
    if (!band) {
        return std::unexpected(token->empty() ? ApiError::MissingField
                                              : ApiError::InvalidJson);
    }
    return defaultRequest(*band);
}

/// The step limit of a whole number; InvalidJson outside 1 to 255.
// uses-cert: stamp GOLD 8E4F-40B9-27F0-0518
std::expected<ScanSteps, ApiError> stepsOf(std::int64_t number)
{
    if (number < kMinScanSteps || number > kMaxScanSteps) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return ScanSteps::make(
               core::Id<ScanStepsTag>{static_cast<std::uint8_t>(number)})
        .transform_error([](core::RangeError) { return ApiError::OutOfRange; });
}

/// The request with the step limit of the body, when it states one.
// uses-cert: stamp GOLD 5B19-61E9-79BF-4F50
std::expected<ScanRequest, ApiError> withSteps(const JsonObject& body,
                                               ScanRequest request)
{
    const auto number = body.integer(keys::kMaxSteps);
    if (!number && number.error() == ApiError::MissingField) {
        return request;
    }
    if (!number) {
        return std::unexpected(number.error());
    }
    const auto steps = stepsOf(*number);
    if (!steps) {
        return std::unexpected(steps.error());
    }
    request.maxSteps = *steps;
    return request;
}

/// The request with the name of the body, when it states one.
// uses-cert: stamp GOLD 3DA7-75A1-70AB-AC6A
std::expected<ScanRequest, ApiError> withName(const JsonObject& body,
                                              ScanRequest request)
{
    const auto text = body.text(keys::kName);
    if (!text && text.error() == ApiError::MissingField) {
        return request;
    }
    if (!text) {
        return std::unexpected(text.error());
    }
    const auto name = ScanName::make(*text);
    if (!name) {
        return std::unexpected(ApiError::InvalidJson);
    }
    request.name = *name;
    return request;
}

/// The whole request of a search.
// uses-cert: stamp GOLD 6E0E-9570-9427-E49D
std::expected<ScanRequest, ApiError> scanOf(const JsonObject& body)
{
    return bandRequest(body)
        .and_then([&body](ScanRequest request) {
            return withSteps(body, std::move(request));
        })
        .and_then([&body](ScanRequest request) {
            return withName(body, std::move(request));
        });
}

/// The band a band scan asks for, FM when it names none.
// uses-cert: stamp GOLD 85A9-267F-4E3F-B9E8
std::expected<TunerBand, ApiError> bandScanOf(const JsonObject& body)
{
    const auto token = body.text(keys::kBand);
    if (!token && token.error() == ApiError::MissingField) {
        return TunerBand::Fm;
    }
    const auto band = token ? bandOfToken(*token) : std::nullopt;
    if (!band) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *band;
}

/// Adds the DAB service when there is one.
// uses-cert: stamp GOLD 06A4-ACB9-42FF-FDFD
void addAddress(JsonBuilder& object, const std::optional<DabAddress>& dab)
{
    if (!dab) {
        return;
    }
    object.addUnsigned(keys::kFreqIndex, dab->freqIndex.value());
    object.addUnsigned(keys::kServiceId, dab->service.value());
    object.addUnsigned(keys::kComponentId, dab->component.value());
}

/// One FM station of the list.
// uses-cert: stamp GOLD CC3B-A1D6-32EA-B923
JsonBuilder fmStation(const FmStationHit& hit)
{
    JsonBuilder object;
    object.addSigned(keys::kFrequencyKhz, hit.frequency.value());
    object.addSigned(keys::kRssiDbuv, hit.rssi.value());
    object.addSigned(keys::kSnrDb, hit.snr.value());
    addFilled(object, keys::kStationName, hit.stationName);
    return object;
}

/// One DAB service of the list.
// uses-cert: stamp GOLD 6C54-563F-584C-DAF9
JsonBuilder dabStation(const DabStationHit& hit)
{
    JsonBuilder object;
    object.addSigned(keys::kFrequencyKhz, hit.frequency.value());
    object.addText(keys::kChannel, hit.channel);
    addAddress(object, hit.address);
    addFilled(object, keys::kStationName, hit.stationName);
    if (hit.list == ScanCompleteness::Incomplete) {
        object.addBool(keys::kPartial, JsonBool{true});
    }
    return object;
}

/// The stations of both lists; only one of them is filled.
// uses-cert: stamp GOLD 585B-C033-DBE3-9076
JsonArrayBuilder stationsOf(const BandScanView& scan)
{
    JsonArrayBuilder list;
    for (const FmStationHit& hit : scan.fm) {
        list.addObject(fmStation(hit));
    }
    for (const DabStationHit& hit : scan.dab) {
        list.addObject(dabStation(hit));
    }
    return list;
}

}  // namespace

// uses-cert: stamp GOLD B439-5AF7-610C-CB05
std::expected<ScanRequest, ApiError> parseScanRequest(std::string_view body)
{
    return JsonReader::parse(body).and_then(scanOf);
}

// uses-cert: stamp GOLD 2B2F-6D78-C620-09E6
std::expected<TunerBand, ApiError> parseBandScanRequest(std::string_view body)
{
    if (body.empty()) {
        return TunerBand::Fm;
    }
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return bandScanOf(*object);
}

// uses-cert: stamp GOLD 1134-7523-A8CA-EC05
std::string serializeScanOutcome(const ScanOutcome& outcome)
{
    JsonBuilder body;
    body.addText(keys::kStatus, outcome.match == ScanMatch::Found
                                    ? tokens::kFound
                                    : tokens::kStationNotFound);
    body.addText(keys::kBand, tokenOfBand(outcome.band));
    body.addUnsigned(keys::kSteps, outcome.steps.value());
    if (outcome.frequency) {
        body.addSigned(keys::kFrequencyKhz, outcome.frequency->value());
    }
    addAddress(body, outcome.dab);
    addFilled(body, keys::kStationName, outcome.stationName);
    return body.str();
}

// uses-cert: stamp GOLD 3759-5B72-2B16-CA17
std::string serializeBandScan(const BandScanView& scan)
{
    JsonBuilder body;
    body.addArray(keys::kStations, stationsOf(scan));
    body.addBool(keys::kComplete,
                 JsonBool{scan.completeness == ScanCompleteness::Complete});
    return body.str();
}

}  // namespace api
