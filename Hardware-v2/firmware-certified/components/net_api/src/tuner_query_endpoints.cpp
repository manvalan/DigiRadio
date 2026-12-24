// uses-cert: stamp-file GOLD 688B-F5AF-30B8-5572
/// @file
/// The tuner queries: ask the gate, read the port, write the JSON.

#include "api/tuner_query_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/tuner_codec.hpp"

namespace api {

namespace {

/// What both queries serve.
constexpr Route kQueryRoute{boot::HttpMethod::Get,
    commands::CommandId::RadioRead};

}  // namespace

// uses-cert: stamp GOLD BD37-DD61-5DBE-F9CE
boot::HttpResponse TunerStatusEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    const auto status = tuner_.status();
    if (!status) {
        return portFailureResponse(PortDomain::TunerStatus, status.error());
    }
    return okResponse(serializeTunerStatus(*status));
}

// uses-cert: stamp GOLD 76E7-02D0-D7C2-5D35
boot::HttpResponse TunerServicesEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    const auto services = tuner_.services();
    if (!services) {
        return portFailureResponse(PortDomain::Tuner, services.error());
    }
    return okResponse(serializeServices(*services));
}

}  // namespace api
