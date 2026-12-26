// uses-cert: stamp-file GOLD 184E-B97D-375B-631B
/// @file
/// What the source route and the mute say for every failure of the DSP task.
#pragma once

#include <array>
#include <utility>

#include "dsp/dsp_error.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports::test {

/// The answers of the adapters to one cause of the DSP task.
// uses-cert: stamp GOLD 9897-ED0E-729E-0534
struct CauseOutcome {
    /// What the DSP task answered.
    dsp::DspError cause;
    /// What SourceRouteAdapter::route says.
    svc::SourceError route;
    /// What MuteAdapter::mute says.
    svc::SourceError mute;
    /// What MuteAdapter::unmute says.
    svc::SourceError unmute;
};

namespace outcomes {

using enum dsp::DspError;
using Says = svc::SourceError;

/// Every value of dsp::DspError, in its order.
inline constexpr std::array kCauses{
    CauseOutcome{Spi, Says::RouteFailed, Says::MuteFailed, Says::UnmuteFailed},
    CauseOutcome{NotPowered, Says::AnalogOff, Says::AnalogOff, Says::AnalogOff},
    CauseOutcome{Unhealthy, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{PllNoLock, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{CoreNotRunning, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{Download, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{BadArgument, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{Timeout, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{BadImage, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{OptionMismatch, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{Busy, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{OutcomeUnknown, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{Unstable, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{ReadbackMismatch, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{ForeignProgram, Says::RouteFailed, Says::MuteFailed,
                 Says::UnmuteFailed},
    // A held sound: the route keeps the reason, the mute loses it.
    CauseOutcome{HeldStopping, Says::HeldStopping, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{HeldSleepFade, Says::HeldSleepFade, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{HeldDspDownload, Says::HeldDspDownload, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{HeldOta, Says::HeldOta, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{HeldRestart, Says::HeldRestart, Says::MuteFailed,
                 Says::UnmuteFailed},
    CauseOutcome{HeldStandby, Says::HeldStandby, Says::MuteFailed,
                 Says::UnmuteFailed},
};

static_assert(kCauses.size() == std::to_underlying(HeldStandby) + 1,
              "every cause of the DSP task needs its row");

}  // namespace outcomes
}  // namespace dsp_ports::test
