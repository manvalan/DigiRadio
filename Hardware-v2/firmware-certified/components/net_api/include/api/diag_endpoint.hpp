// uses-cert: stamp-file GOLD 75BD-CD08-44A4-1D7B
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
// uses-cert: stamp GOLD 24F3-A0CA-D660-19C2
class DiagEndpoint final : public boot::IEndpoint {
public:
    /// Uses the source and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD D5B3-6676-B266-6F3F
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
