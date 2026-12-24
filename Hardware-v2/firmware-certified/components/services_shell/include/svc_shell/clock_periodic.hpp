// uses-cert: stamp-file GOLD 96AD-AA23-FB99-EA68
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
// uses-cert: stamp GOLD 789C-362C-ECD2-DD2B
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
