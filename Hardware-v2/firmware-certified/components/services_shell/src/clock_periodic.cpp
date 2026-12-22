// uses-cert: stamp-file GOLD 6825-C97A-AA74-B9BF
/// @file
/// One period of the clock.

#include "svc_shell/clock_periodic.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 12CF-8C12-D055-DD05
ClockPeriodic::ClockPeriodic(SntpTimeSource& sntp, svc::TimeSync& sync,
                             const boot::NetworkStackStatusCell& network)
    : sntp_(sntp), sync_(sync), network_(network)
{
}

// uses-cert: stamp GOLD 0E98-88BC-9888-6A4E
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
