// uses-cert: stamp-file GOLD 5CBF-2F79-455E-B5ED
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD 34B6-EDB1-B5F1-7177
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const boot::IOtaState& update) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference,
            {audio.services.listening.standby, power.status,
             power.side.battery(), update}};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD D6C8-4628-6899-D5E7
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, speaker, parts.idle.standby, parts.idle.power,
              parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
