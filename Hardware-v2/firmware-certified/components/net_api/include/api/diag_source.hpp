// uses-cert: stamp-file GOLD D66E-5E18-7A8F-0528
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
// uses-cert: stamp GOLD BED4-6DF5-3D6F-B42A
class IDiagSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IDiagSource() = default;

    /// What the board says now.
    [[nodiscard]] virtual std::expected<DiagReport, PortFailure>
    diagnostics() const = 0;
};

}  // namespace api
