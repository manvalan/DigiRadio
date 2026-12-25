// uses-cert: stamp-file GOLD 7203-A661-20DE-9932
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD B906-2032-5FBB-91B1
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const ServicesViews& views) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference,
            {audio.services.listening.standby, power.status,
             power.side.battery(), views.system.update,
             views.power.speaker},
            {power.restartPending, audio.dsp.exchange.gate.stopping}};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 7962-6187-5870-016F
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control,
             parts.guards.stopping}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet,
                                       parts.guards.restart}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, parts.idle.speaker, parts.idle.standby,
              parts.idle.power, parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
