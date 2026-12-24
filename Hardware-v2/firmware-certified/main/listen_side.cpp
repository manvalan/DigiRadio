// uses-cert: stamp-file GOLD E1F0-0165-7848-5B5C
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD 068C-95D6-5315-5528
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const ServicesViews& views) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference,
            {audio.services.listening.standby, power.status,
             power.side.battery(), views.system.update,
             views.speaker}};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 2D8D-5B76-BB30-19DE
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, parts.idle.speaker, parts.idle.standby,
              parts.idle.power, parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
