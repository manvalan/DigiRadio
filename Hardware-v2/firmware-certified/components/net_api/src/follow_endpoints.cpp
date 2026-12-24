// uses-cert: stamp-file GOLD 6550-180D-4048-175F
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

// uses-cert: stamp GOLD BEF4-E5ED-3198-C99D
boot::HttpResponse AfFollowEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 5152-7999-13D1-B581
boot::HttpResponse AfFollowEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return statsAnswer();
}

// uses-cert: stamp GOLD 3E16-84A8-DA1E-7DEA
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

// uses-cert: stamp GOLD 1E18-30B8-A78C-04FC
boot::HttpResponse AfFollowEndpoint::statsAnswer() const
{
    const auto stats = port_.stats();
    if (!stats) {
        return portFailureResponse(PortDomain::Tuner, stats.error());
    }
    return okResponse(serializeAfStats(*stats));
}

// uses-cert: stamp GOLD C5D0-9D7D-D75E-1C68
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
