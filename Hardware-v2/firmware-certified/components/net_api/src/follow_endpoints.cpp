// uses-cert: stamp-file GOLD C9B0-3C6E-1372-41D8
/// @file
/// The following and signal routes: gate, one call of the port, answer.

#include "api/follow_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/follow_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the two reads serve.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::RadioRead};
/// What a change of the following serves.
constexpr Route kWriteRoute{boot::HttpMethod::Post,
                            commands::CommandId::RadioControl};

}  // namespace

// uses-cert: stamp GOLD BCBD-3015-886B-4B5C
boot::HttpResponse AfFollowEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 35E2-EF1A-0448-0CB7
boot::HttpResponse AfFollowEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return statsAnswer();
}

// uses-cert: stamp GOLD 8393-B621-2B3B-2D21
boot::HttpResponse AfFollowEndpoint::write(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto settings = parseAfSettings(request.body);
    if (!settings) {
        return requestErrorResponse(BodyRule::ByMember, settings.error());
    }
    const auto applied = port_.apply(*settings);
    if (!applied) {
        return portFailureResponse(PortDomain::Tuner, applied.error());
    }
    return statsAnswer();
}

// uses-cert: stamp GOLD AAF6-D01B-472B-7409
boot::HttpResponse AfFollowEndpoint::statsAnswer() const
{
    const auto stats = port_.stats();
    if (!stats) {
        return portFailureResponse(PortDomain::Tuner, stats.error());
    }
    return okResponse(serializeAfStats(*stats));
}

// uses-cert: stamp GOLD 50DF-8743-68F1-17FB
boot::HttpResponse SignalEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto signal = port_.quality();
    if (!signal) {
        return portFailureResponse(PortDomain::Tuner, signal.error());
    }
    return okResponse(serializeSignalQuality(*signal));
}

}  // namespace api
