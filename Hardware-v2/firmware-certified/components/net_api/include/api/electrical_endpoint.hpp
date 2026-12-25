// uses-cert: stamp-file GOLD 6F27-A232-240B-228A
/// @file
/// GET /api/system/electrical: the readings of the power monitor, the
/// estimates and the history. It touches no bus and writes nothing.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "power/history_cell.hpp"
#include "power/loads_view.hpp"
#include "power/power_status_cell.hpp"

namespace api {

/// What the route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD 863F-1212-E8E5-2E00
struct ElectricalPorts {
    /// The last status of the power monitor.
    const power::PowerStatusCell& status;
    /// The history.
    const power::HistoryCell& history;
    /// The loads.
    const power::ILoadsView& loads;
    /// The command gate.
    const ICommandGate& gate;
};

/// Read-only; serializeElectrical() describes the body. A query it cannot
/// read answers 400 invalid_query.
// uses-cert: stamp GOLD 11F7-CC51-891E-3E3C
class ElectricalEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD 2CAE-D8BC-2A7B-23FB
    explicit ElectricalEndpoint(const ElectricalPorts& ports) noexcept
        : ports_(ports)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ElectricalPorts ports_;
};

}  // namespace api
