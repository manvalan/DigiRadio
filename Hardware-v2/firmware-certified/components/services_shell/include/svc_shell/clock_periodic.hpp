// uses-cert: stamp-file GOLD 2535-7F18-DAE5-FBEB
/// @file
/// Work of the clock in the periodic cycle of the services.
#pragma once

#include "boot/network_stack_status.hpp"
#include "core/periodic.hpp"
#include "svc/time_sync.hpp"
#include "svc_shell/sntp_time_source.hpp"

namespace svc_shell {

/// At every period starts SNTP, if the network stack is up and the client is
/// not running, and carries the samples to the clock. It has no task.
// uses-cert: stamp GOLD C645-320E-3AB0-9CA0
class ClockPeriodic final : public core::IPeriodic {
public:
    /// The three objects must outlive the work.
    ClockPeriodic(SntpTimeSource& sntp, svc::TimeSync& sync,
                  const boot::NetworkStackStatusCell& network);

    void tick(core::Instant<core::ms> now) override;

private:
    SntpTimeSource& sntp_;
    svc::TimeSync& sync_;
    const boot::NetworkStackStatusCell& network_;
};

}  // namespace svc_shell
