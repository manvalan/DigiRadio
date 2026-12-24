// uses-cert: stamp-file GOLD 327E-DD07-2E3E-19EE
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD 2A61-DC95-6C51-8AD2
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const boot::IOtaState& update) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference, power.restartPending,
            {audio.services.listening.standby, power.status,
             power.side.battery(), update}};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 5B2D-5EA2-9C79-C389
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet, parts.restart}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, speaker, parts.idle.standby, parts.idle.power,
              parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
