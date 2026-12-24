// uses-cert: stamp-file GOLD 66AA-23E1-D3C6-E3BC
/// @file
/// The diagnostics: gate, one run of the source, bounded answer.

#include "api/diag_endpoint.hpp"

#include "api/diag_codec.hpp"
#include "api/endpoint_answers.hpp"

namespace api {

namespace {

/// What the endpoint serves.
constexpr Route kDiagRoute{boot::HttpMethod::Get, commands::CommandId::Diag};

/// True when no list of the report is longer than its limit.
// uses-cert: stamp GOLD 69C9-C843-3249-F233
bool isBounded(const DiagReport &report)
{
    const bool tasks =
        !report.system || report.system->stacks.size() <= kMaxDiagTasks;
    return tasks && report.checks.size() <= kMaxDiagChecks;
}

}  // namespace

// uses-cert: stamp GOLD 7AAC-59BA-8931-4C6F
boot::HttpResponse DiagEndpoint::handle(const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kDiagRoute, gate_)) {
        return *refusal;
    }
    const auto report = source_.diagnostics();
    if (!report) {
        return portFailureResponse(PortDomain::Diagnostics, report.error());
    }
    if (!isBounded(*report)) {
        return portFailureResponse(PortDomain::Diagnostics,
                                   PortFailure::Rejected);
    }
    return okResponse(serializeDiag(*report));
}

}  // namespace api
