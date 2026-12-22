// uses-cert: stamp-file GOLD 57F2-EEA8-75A8-7012
/// @file
/// The calibration routes: gate, body, one call of the port, answer.

#include "api/calibration_endpoints.hpp"

#include "api/calibration_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/long_constants.hpp"
#include "long_refusal.hpp"

namespace api {

namespace {

/// What a calibration serves: it writes the NVS.
constexpr Route kCalibrateRoute{boot::HttpMethod::Post,
                                commands::CommandId::RadioCalibrate};

}  // namespace

// uses-cert: stamp GOLD 6B08-4AB8-A2FF-1086
boot::HttpResponse AntennaCalibrationEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kCalibrateRoute, gate_)) {
        return *refusal;
    }
    const auto calibration = parseAntennaCalibration(request.body);
    if (!calibration) {
        return requestErrorResponse(BodyRule::AlwaysInvalidJson,
                                    calibration.error());
    }
    const auto saved = port_.saveAntennaCap(*calibration);
    if (!saved) {
        return portFailureResponse(PortDomain::Tuner, saved.error());
    }
    return okResponse(serializeAntennaSaved(*calibration));
}

std::expected<CrystalMeasureRequest, boot::HttpResponse>
// uses-cert: stamp GOLD 397F-F757-3FCF-013F
CrystalMeasureEndpoint::requestOf(const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kCalibrateRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto parsed = parseCrystalMeasure(request.body);
    if (!parsed) {
        return std::unexpected(requestErrorResponse(
            BodyRule::AlwaysInvalidJson, parsed.error()));
    }
    return *parsed;
}

// uses-cert: stamp GOLD 465C-E76C-685B-BAC5
std::optional<boot::HttpResponse> CrystalMeasureEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(requestOf(request));
}

// uses-cert: stamp GOLD 7B64-3B81-C41C-82D9
boot::HttpResponse CrystalMeasureEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto parsed = requestOf(request);
    if (!parsed) {
        return parsed.error();
    }
    const auto proposal =
        port_.measureCrystal(*parsed, kXtalMeasureDeadline);
    if (!proposal) {
        return calibrationFailureResponse(proposal.error());
    }
    return okResponse(serializeCrystalProposal(*proposal));
}

std::expected<CrystalChange, boot::HttpResponse>
// uses-cert: stamp GOLD A486-A80F-BF78-6F68
CrystalCalibrationEndpoint::changeOf(const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kCalibrateRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    if (update_.inProgress()) {
        return std::unexpected(
            calibrationFailureResponse(CalibrationFailure::Busy));
    }
    const auto parsed = parseCrystalChange(request.body);
    if (!parsed) {
        return std::unexpected(requestErrorResponse(
            BodyRule::AlwaysInvalidJson, parsed.error()));
    }
    return *parsed;
}

// uses-cert: stamp GOLD E3EE-C881-9801-218D
std::optional<boot::HttpResponse> CrystalCalibrationEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(changeOf(request));
}

// uses-cert: stamp GOLD BA46-65B7-B6FE-9584
boot::HttpResponse CrystalCalibrationEndpoint::complete(
    const boot::HttpRequest& request)
{
    const auto change = changeOf(request);
    if (!change) {
        return change.error();
    }
    const auto applied =
        port_.applyCrystal(*change, kXtalCalibrateDeadline);
    if (!applied) {
        return calibrationFailureResponse(applied.error());
    }
    return okResponse(serializeCrystalApplied(*applied));
}

}  // namespace api
