// uses-cert: stamp-file GOLD E25C-BC2E-477E-C4B4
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
// uses-cert: stamp GOLD BBA7-A77F-4775-C4D3
bool isBounded(const DiagReport &report)
{
    const bool tasks =
        !report.system || report.system->stacks.size() <= kMaxDiagTasks;
    return tasks && report.checks.size() <= kMaxDiagChecks;
}

}  // namespace

// uses-cert: stamp GOLD B81D-0A8E-D5B6-D493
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
