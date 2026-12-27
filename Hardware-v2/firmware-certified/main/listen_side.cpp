// uses-cert: stamp-file GOLD 87D4-3724-7237-B67E
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD 8778-A5D8-97F4-054E
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const ServicesViews& views) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference,
            {audio.services.listening.standby, power.status,
             power.side.battery(), views.system.update,
             views.power.speaker},
            {power.restartPending, audio.dsp.exchange.gate.stopping,
             audio.dsp.exchange.gate.standby}};
}

// uses-cert: stamp GOLD 2FD9-970B-23FF-67EA
composition::CutoffPorts cutoffPortsOf(AudioSide& audio,
    const boot::IOtaState& update, svc::ISleepControl& sleep) noexcept
{
    return {audio.services.listening.standby, update, sleep,
            audio.dsp.exchange.gate.standby};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 03DE-B9CB-47C3-03B4
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control,
             parts.guards.stopping, parts.guards.standby}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet,
                                       parts.guards.restart,
                                       parts.idle.battery}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, parts.idle.speaker, parts.idle.standby,
              parts.idle.power, parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
