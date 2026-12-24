// uses-cert: stamp-file GOLD 7B38-9EB1-96C5-1FCB
/// @file
/// Port through which the HTTP layer reaches the diagnostics of the board.
#pragma once

#include <expected>

#include "api/api_constants.hpp"
#include "api/diag_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The diagnostics. A run only reads: it changes nothing, confirms no image
/// and switches no supply on. It must answer within kPortReplyTimeoutMs,
/// with Timeout past it. A check that could not be read is returned as
/// NotRun or MeasuredFailed, never left out and never as MeasuredOk. At most
/// kMaxDiagChecks checks and kMaxDiagTasks task stacks.
// uses-cert: stamp GOLD 2E04-6344-AF28-9724
class IDiagSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IDiagSource() = default;

    /// What the board says now.
    [[nodiscard]] virtual std::expected<DiagReport, PortFailure>
    diagnostics() const = 0;
};

}  // namespace api
