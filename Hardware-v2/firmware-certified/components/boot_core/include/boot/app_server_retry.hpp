// uses-cert: stamp-file GOLD 2F63-53D7-4BC8-D166
/// @file
/// Retry of an application server that did not start.
#pragma once

#include <optional>

#include "boot/network_stack_status.hpp"
#include "boot/network_up_start.hpp"
#include "core/point.hpp"

namespace boot {

/// Asks the port again for an application server that is published as
/// failed. The delay does not grow, and nothing here leaves the image.
// uses-cert: stamp GOLD DC02-3C05-C646-E2EF
class AppServerRetry {
public:
    /// Uses the port and the status, which must outlive it.
    AppServerRetry(INetworkUpStart& networkUp,
                   const NetworkStackStatusCell& status) noexcept;

    /// Counts the delay from the first call that sees the failure and asks
    /// the port once it is over.
    void retry(core::Instant<core::ms> now);

private:
    INetworkUpStart& networkUp_;
    const NetworkStackStatusCell& status_;
    std::optional<core::Instant<core::ms>> next_{};
};

}  // namespace boot
