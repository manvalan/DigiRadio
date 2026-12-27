// uses-cert: stamp-file GOLD FD4A-E204-0BAA-FB60
/// @file
/// The routes of the trial image of the Si4684.

#include "api/trial_endpoints.hpp"

#include <type_traits>

#include "api/endpoint_answers.hpp"
#include "api/status_answers.hpp"
#include "api/trial_codec.hpp"
#include "api/trial_constants.hpp"

namespace api {

namespace {

/// What the reads serve.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::RadioRead};

/// What a write serves: the gate of the antenna calibration.
constexpr Route kWriteRoute{boot::HttpMethod::Put,
                            commands::CommandId::RadioCalibrate};

/// What the return to the factory values serves.
constexpr Route kFactoryRoute{boot::HttpMethod::Post,
                              commands::CommandId::RadioCalibrate};

/// 403 protected_property, 409 trial_full, or the failure of the radio.
// uses-cert: stamp GOLD A929-28CB-C299-0758
boot::HttpResponse faultResponse(const TrialFault& fault)
{
    if (const auto* failure = std::get_if<PortFailure>(&fault)) {
        return portFailureResponse(PortDomain::Tuner, *failure);
    }
    if (std::get<TrialRefusal>(fault) == TrialRefusal::Protected) {
        return {boot::HttpStatus::Forbidden, errorAnswer(kTrialProtected)};
    }
    return {boot::HttpStatus::Conflict, errorAnswer(kTrialFull)};
}

/// 400 bad_address.
// uses-cert: stamp GOLD ACD6-456C-9DBB-27D0
boot::HttpResponse badAddressResponse()
{
    return {boot::HttpStatus::BadRequest, errorAnswer(kTrialBadAddress)};
}

}  // namespace

// uses-cert: stamp GOLD C6D2-52D8-EA9D-CBC3
TrialPropertyEndpoint::TrialPropertyEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 9917-FA4E-CEDB-3AAE
boot::HttpResponse TrialPropertyEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD D683-EE97-F350-E44B
boot::HttpResponse TrialPropertyEndpoint::read(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    const auto address = parseTrialQueryAddress(request.query);
    if (!address) {
        return badAddressResponse();
    }
    const auto read = ports_.trial.read(*address);
    if (!read) {
        return faultResponse(read.error());
    }
    return okResponse(serializeTrialProperty(*read));
}

// uses-cert: stamp GOLD F28D-D6D2-83FE-2822
boot::HttpResponse TrialPropertyEndpoint::write(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, ports_.gate)) {
        return *refusal;
    }
    const auto property = parseTrialWrite(request.body);
    if (!property) {
        return badAddressResponse();
    }
    const auto written = ports_.trial.write(*property);
    if (!written) {
        return faultResponse(written.error());
    }
    return okResponse(serializeTrialWrite(*written));
}

// uses-cert: stamp GOLD A5BA-4799-5D5F-273C
TrialTestRssiEndpoint::TrialTestRssiEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 90E0-AA28-F075-6B96
boot::HttpResponse TrialTestRssiEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    const auto rssi = ports_.trial.testRssi();
    if (!rssi) {
        return faultResponse(rssi.error());
    }
    return okResponse(serializeTrialRssi(*rssi));
}

// uses-cert: stamp GOLD 8EDA-B09C-BF75-BF6D
TrialStateEndpoint::TrialStateEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 6386-F018-3B2C-9C39
boot::HttpResponse TrialStateEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    PropertyTrialState state = ports_.trial.state();
    state.fallback = ports_.boot.powerUp().fallback.has_value();
    return okResponse(serializeTrialState(state));
}

// uses-cert: stamp GOLD 5265-9FAB-C8D5-CAC9
TrialFactoryEndpoint::TrialFactoryEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 0ADC-895F-A58C-9C5C
boot::HttpResponse TrialFactoryEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal =
            refusalOf(request, kFactoryRoute, ports_.gate)) {
        return *refusal;
    }
    ports_.boot.clear();
    const auto done = ports_.trial.factory();
    if (!done) {
        return faultResponse(done.error());
    }
    return okResponse(serializeTrialState(ports_.trial.state()));
}

// uses-cert: stamp GOLD 567C-2A61-0A8F-A5E2
TrialSignalEndpoint::TrialSignalEndpoint(const TrialPorts& ports) noexcept
    : ports_(ports)
{
}

// uses-cert: stamp GOLD 85FB-9214-C7C3-5929
boot::HttpResponse TrialSignalEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, ports_.gate)) {
        return *refusal;
    }
    const auto signal = ports_.trial.signal();
    if (!signal) {
        return faultResponse(signal.error());
    }
    return okResponse(serializeTrialSignal(*signal));
}

}  // namespace api
