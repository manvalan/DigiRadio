// uses-cert: stamp-file GOLD CB23-EE1F-2258-161C
/// @file
/// Diagnosis: GET and POST /api/dsp/cell.
#pragma once

#include "api/cell_port.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Reads a cell, or writes one and answers what it holds then.
// uses-cert: stamp GOLD F931-1343-C356-9B82
class CellEndpoint final : public boot::IEndpoint {
public:
    /// Serves both routes over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 5203-A85A-6F26-0829
    CellEndpoint(ICellPort& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    ICellPort& port_;
    const ICommandGate& gate_;
};

}  // namespace api
