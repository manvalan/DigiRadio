// uses-cert: stamp-file GOLD 2E1C-9D22-2B49-57AC
/// @file
/// The calibration routes: gate, body, one call of the port, answer.

#include "api/calibration_endpoints.hpp"

#include "api/calibration_codec.hpp"
#include "api/endpoint_answers.hpp"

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

}  // namespace api
