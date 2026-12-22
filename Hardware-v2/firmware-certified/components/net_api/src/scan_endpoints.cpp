// uses-cert: stamp-file GOLD 3B3F-2BE5-29A5-D488
/// @file
/// The scan routes: gate, body, one call of the port, answer.

#include "api/scan_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/scan_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What both scans serve: they change what plays.
constexpr Route kScanRoute{boot::HttpMethod::Post,
                           commands::CommandId::RadioControl};

/// The answer to a refused band scan body.
// uses-cert: stamp GOLD 09BE-D896-1EBC-C82F
boot::HttpResponse bandRefusal(ApiError error)
{
    if (error == ApiError::OutOfRange) {
        return {boot::HttpStatus::BadRequest,
                errorAnswer(tokens::kInvalidBand)};
    }
    return requestErrorResponse(BodyRule::AlwaysInvalidJson, error);
}

}  // namespace

// uses-cert: stamp GOLD C01F-C2F9-CCC7-9107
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

// uses-cert: stamp GOLD 6BCC-88E7-06BC-9252
std::optional<boot::HttpResponse> StationScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    const auto parsed = requestOf(request);
    if (!parsed) {
        return parsed.error();
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 297E-17AF-1177-AD2E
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

// uses-cert: stamp GOLD ACB2-5D20-AE7A-2CC2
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

// uses-cert: stamp GOLD FDB2-3F76-F985-2A71
std::optional<boot::HttpResponse> BandScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    const auto band = bandOf(request);
    if (!band) {
        return band.error();
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 1FFD-AF75-95C6-BD3D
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
