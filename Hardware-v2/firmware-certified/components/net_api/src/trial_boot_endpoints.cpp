// uses-cert: stamp-file GOLD B1B9-A28A-40D2-C563
/// @file
/// The routes of POWER_UP and of the DAB injection of the trial image.

#include "api/trial_boot_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/status_answers.hpp"
#include "api/trial_boot_codec.hpp"
#include "api/trial_constants.hpp"

namespace api {

namespace {

/// What the reads serve.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::RadioRead};

/// What a change serves: the gate of the antenna calibration.
constexpr Route kChangeRoute{boot::HttpMethod::Put,
                             commands::CommandId::RadioCalibrate};

/// 400 with this reason.
// uses-cert: stamp GOLD 395A-317F-6CB8-3BB6
boot::HttpResponse badRequest(std::string_view reason)
{
    return {boot::HttpStatus::BadRequest, errorAnswer(reason)};
}

}  // namespace

// uses-cert: stamp GOLD 7FB7-2DD0-B294-9D77
TrialPowerUpEndpoint::TrialPowerUpEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 4251-A0A9-8929-6964
boot::HttpResponse TrialPowerUpEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return adopt(request);
    }
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    return okResponse(serializeTrialPowerUp(ports_.boot.powerUp()));
}

// uses-cert: stamp GOLD D63F-4A12-FF21-C1F7
boot::HttpResponse TrialPowerUpEndpoint::adopt(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, ports_.gate)) {
        return *refusal;
    }
    const auto values = parseTrialPowerUp(request.body);
    if (!values) {
        return badRequest(kTrialBadBody);
    }
    if (!ports_.boot.adopt(*values)) {
        return badRequest(kTrialOutOfRange);
    }
    return okResponse(serializeTrialPowerUp(ports_.boot.powerUp()));
}

// uses-cert: stamp GOLD 9CF2-55CF-2369-9CF0
TrialInjectionEndpoint::TrialInjectionEndpoint(
    const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 8CB5-F7D8-2A5C-CB19
boot::HttpResponse TrialInjectionEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return choose(request);
    }
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    return okResponse(serializeTrialInjection(ports_.boot.injection()));
}

// uses-cert: stamp GOLD A1F3-0BE4-AB1A-C849
boot::HttpResponse TrialInjectionEndpoint::choose(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, ports_.gate)) {
        return *refusal;
    }
    const auto mode = parseTrialInjection(request.body);
    if (!mode) {
        return badRequest(kTrialBadBody);
    }
    ports_.boot.choose(*mode);
    return okResponse(serializeTrialInjection(ports_.boot.injection()));
}

}  // namespace api
