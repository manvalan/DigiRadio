// uses-cert: stamp-file GOLD 0E00-76BA-EA6C-816B
/// @file
/// The sleep timer and the clock of the services loop.
#include "time_side.hpp"

#include "services_views.hpp"
#include "svc_shell/sntp_constants.hpp"

namespace firmware {

// The client calls back the source: both live as long as the board.
// uses-cert: stamp GOLD 3F02-9C97-B118-64CC
ClockSources::ClockSources(const core::IMonotonicClock& uptime) noexcept
    : network(api, uptime), list{&network}
{
}

/// The work is throttled to once a second from the period of the loop.
// uses-cert: stamp GOLD 9BE3-6DD3-31B0-0DDF
ClockSide::ClockSide(const core::IMonotonicClock& uptime,
                     const boot::NetworkStackStatusCell& network)
    : sources(uptime),
      sync(sources.list, clock),
      periodic(sources.network, sync, network),
      paced(periodic, svc_shell::kClockPeriod),
      health(clock, sources.network, uptime)
{
}

// uses-cert: stamp GOLD DC0B-EA2D-697F-E812
TimeSources timeSourcesOf(AudioSide& audio,
                          const ServicesViews& views) noexcept
{
    return {sleepSourcesOf(audio, views.analog), views.stack};
}

/// The sleep is built first: it is the older of the two steps.
// uses-cert: stamp GOLD 4FC1-7DD6-4147-0601
TimeKeeping::TimeKeeping(const TimeSources& sources, ListenSide& listening,
                         svc::SleepDesk& desk,
                         const core::IMonotonicClock& uptime)
    : sleep(sources.sleep, listening, desk),
      clock(uptime, sources.network)
{
}

}  // namespace firmware
