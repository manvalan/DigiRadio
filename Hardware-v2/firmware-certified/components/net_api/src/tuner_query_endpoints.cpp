// uses-cert: stamp-file GOLD 8A10-0737-54C4-4FFE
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

// uses-cert: stamp GOLD C16D-7290-F775-F6FC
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

// uses-cert: stamp GOLD 98A5-CD52-764F-4707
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
