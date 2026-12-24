// uses-cert: stamp-file GOLD EA24-186B-A504-E1DD
/// @file
/// One period of the clock.

#include "svc_shell/clock_periodic.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD C1E5-2F43-DB26-02FA
ClockPeriodic::ClockPeriodic(SntpTimeSource& sntp, svc::TimeSync& sync,
                             const boot::NetworkStackStatusCell& network)
    : sntp_(sntp), sync_(sync), network_(network)
{
}

// uses-cert: stamp GOLD 1812-4B1E-A7F4-54F0
void ClockPeriodic::tick(core::Instant<core::ms>)
{
    if (network_.get() == boot::NetworkStackStatus::Started &&
        sntp_.state() != SntpState::Running) {
        // A failure shows in the state of the source; the next period
        // tries again.
        static_cast<void>(sntp_.start());
    }
    sync_.step();
}

}  // namespace svc_shell
