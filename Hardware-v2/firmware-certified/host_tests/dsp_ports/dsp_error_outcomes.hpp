// uses-cert: stamp-file GOLD 3D04-B76C-BD77-F538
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
    // A held sound keeps its reason everywhere.
    CauseOutcome{HeldStopping, Says::HeldStopping,
                 Says::HeldStopping, Says::HeldStopping},
    CauseOutcome{HeldSleepFade, Says::HeldSleepFade,
                 Says::HeldSleepFade, Says::HeldSleepFade},
    CauseOutcome{HeldDspDownload, Says::HeldDspDownload,
                 Says::HeldDspDownload, Says::HeldDspDownload},
    CauseOutcome{HeldOta, Says::HeldOta, Says::HeldOta, Says::HeldOta},
    CauseOutcome{HeldRestart, Says::HeldRestart,
                 Says::HeldRestart, Says::HeldRestart},
    CauseOutcome{HeldStandby, Says::HeldStandby,
                 Says::HeldStandby, Says::HeldStandby},
};

static_assert(kCauses.size() == std::to_underlying(HeldStandby) + 1,
              "every cause of the DSP task needs its row");

}  // namespace outcomes
}  // namespace dsp_ports::test
