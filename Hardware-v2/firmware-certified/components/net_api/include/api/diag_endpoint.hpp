// uses-cert: stamp-file GOLD 5A20-71DD-5B99-4D6E
/// @file
/// The endpoint of the diagnostics.
#pragma once

#include "api/command_gate.hpp"
#include "api/diag_source.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/diag answers the report of the source and changes nothing;
/// every other method is not served. A source with more checks or tasks
/// than the limits is refused as "rejected", so that no failing check is
/// ever cut off the list.
// uses-cert: stamp GOLD 68EA-C968-406F-9681
class DiagEndpoint final : public boot::IEndpoint {
public:
    /// Uses the source and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 8EC6-C4AA-AE4F-3682
    DiagEndpoint(const IDiagSource &source, const ICommandGate &gate) noexcept
        : source_(source), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    const IDiagSource &source_;
    const ICommandGate &gate_;
};

}  // namespace api
