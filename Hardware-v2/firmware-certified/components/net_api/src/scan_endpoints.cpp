// uses-cert: stamp-file GOLD F185-A8FD-3E7A-D06C
/// @file
/// The scan routes: gate, body, one call of the port, answer.

#include "api/scan_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/scan_codec.hpp"
#include "api/status_answers.hpp"
#include "long_refusal.hpp"

namespace api {

namespace {

/// What both scans serve: they change what plays.
constexpr Route kScanRoute{boot::HttpMethod::Post,
                           commands::CommandId::RadioControl};

/// The answer to a refused band scan body.
// uses-cert: stamp GOLD A788-55A3-2A10-3162
boot::HttpResponse bandRefusal(ApiError error)
{
    if (error == ApiError::OutOfRange) {
        return {boot::HttpStatus::BadRequest,
                errorAnswer(tokens::kInvalidBand)};
    }
    return requestErrorResponse(BodyRule::AlwaysInvalidJson, error);
}

}  // namespace

// uses-cert: stamp GOLD 4F75-0124-5F4B-6C6C
std::expected<ScanRequest, boot::HttpResponse> StationScanEndpoint::requestOf(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kScanRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto parsed = parseScanRequest(request.body);
    if (!parsed) {
        return std::unexpected(
            requestErrorResponse(BodyRule::ByMember, parsed.error()));
    }
    return *parsed;
}

// uses-cert: stamp GOLD 0D62-EC7B-7394-25D1
std::optional<boot::HttpResponse> StationScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(requestOf(request));
}

// uses-cert: stamp GOLD 9532-EFD3-9604-979D
boot::HttpResponse StationScanEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto parsed = requestOf(request);
    if (!parsed) {
        return parsed.error();
    }
    const auto outcome = port_.scanStation(*parsed, kStationScanDeadline);
    if (!outcome) {
        return portFailureResponse(PortDomain::Tuner, outcome.error());
    }
    return okResponse(serializeScanOutcome(*outcome));
}

// uses-cert: stamp GOLD 39A1-FC47-B011-B995
std::expected<TunerBand, boot::HttpResponse> BandScanEndpoint::bandOf(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kScanRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto band = parseBandScanRequest(request.body);
    if (!band) {
        return std::unexpected(bandRefusal(band.error()));
    }
    return *band;
}

// uses-cert: stamp GOLD B6D6-0636-D38E-4587
std::optional<boot::HttpResponse> BandScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(bandOf(request));
}

// uses-cert: stamp GOLD 2B2B-410E-AD15-4EFB
boot::HttpResponse BandScanEndpoint::complete(const boot::HttpRequest& request)
{
    const auto band = bandOf(request);
    if (!band) {
        return band.error();
    }
    const auto scan = port_.scanBand(*band, kBandScanDeadline);
    if (!scan) {
        return portFailureResponse(PortDomain::Tuner, scan.error());
    }
    return okResponse(serializeBandScan(*scan));
}

}  // namespace api
