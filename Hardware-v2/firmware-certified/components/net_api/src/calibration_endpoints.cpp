// uses-cert: stamp-file GOLD 1F16-FC2B-B15D-AE16
/// @file
/// The calibration routes: gate, body, one call of the port, answer.

#include "api/calibration_endpoints.hpp"

#include "api/calibration_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/job_failure.hpp"
#include "api/long_constants.hpp"
#include "long_refusal.hpp"

namespace api {

namespace {

/// What a calibration serves: it writes the NVS.
constexpr Route kCalibrateRoute{boot::HttpMethod::Post,
                                commands::CommandId::RadioCalibrate};

}  // namespace

// uses-cert: stamp GOLD F457-18C2-A2E3-F043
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
// uses-cert: stamp GOLD 3C3A-7026-FA34-3ED1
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

// uses-cert: stamp GOLD 9CF3-1A6C-D090-4A1D
std::optional<boot::HttpResponse> CrystalMeasureEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(requestOf(request));
}

// uses-cert: stamp GOLD 13BA-1E00-E31F-9FCC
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
// uses-cert: stamp GOLD BE54-2634-33C8-5EFB
CrystalCalibrationEndpoint::changeOf(const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kCalibrateRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    if (update_.inProgress()) {
        // As every write of the crystal job.
        return std::unexpected(forbiddenResponse());
    }
    const auto parsed = parseCrystalChange(request.body);
    if (!parsed) {
        return std::unexpected(
            jobFailureResponse(bodyFailureOf(parsed.error())));
    }
    return *parsed;
}

// uses-cert: stamp GOLD C60D-7A5F-4ADF-F714
std::optional<boot::HttpResponse> CrystalCalibrationEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    return refusalIn(changeOf(request));
}

// uses-cert: stamp GOLD 588D-C437-17CB-0A67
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
