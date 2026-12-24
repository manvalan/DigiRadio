// uses-cert: stamp-file GOLD AF3B-296A-3586-1DE3
/// @file
/// The start of a listening command: on, coming on or refused.

#include "api/listen_answers.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/platform_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// Whether the channel may switch the analog side on, as POST
/// /api/analog/on asks.
// uses-cert: stamp GOLD F17B-F443-0616-E474
bool mayStart(const ICommandGate& gate)
{
    return gate.verdict(commands::CommandId::AnalogOn) ==
           commands::Verdict::Allowed;
}

/// A refused switch-on. Denied means the channel may not switch on: the
/// answer stays the one of a tuner with the analog side off.
// uses-cert: stamp GOLD E7C6-B266-7721-253F
boot::HttpResponse refusedStart(platform::PlatformError error)
{
    if (error == platform::PlatformError::Denied) {
        return portFailureResponse(PortDomain::Tuner, PortFailure::AnalogOff);
    }
    return platformFailureResponse(error);
}

}  // namespace

// uses-cert: stamp GOLD 67DF-6F3C-B55D-7DAD
std::optional<boot::HttpResponse> listenStop(
    const ListenPorts& ports, const std::optional<svc::TuneTarget>& target)
{
    if (!mayStart(ports.gate)) {
        return std::nullopt;
    }
    const auto started =
        ports.start.start(target, commands::Channel::Http, ports.clock.now());
    if (!started) {
        return refusedStart(started.error());
    }
    if (*started == ListenStart::Starting) {
        return boot::HttpResponse{boot::HttpStatus::Accepted,
                                  statusAnswer(tokens::kStarting)};
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD F769-7AAD-4BC0-8B99
void listenedOver(const ListenPorts& ports)
{
    if (mayStart(ports.gate)) {
        ports.start.listened(commands::Channel::Http);
    }
}

}  // namespace api
