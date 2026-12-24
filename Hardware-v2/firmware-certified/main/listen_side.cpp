// uses-cert: stamp-file GOLD 05DA-B52B-67BC-AA54
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD 9E7A-10A7-804C-EF0C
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
// uses-cert: stamp GOLD C209-F87A-1C0D-23EA
ListenSide::ListenSide(const ListenSideParts& parts) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet}),
      stopper({starter, quiet, parts.dispatcher, parts.control}),
      keeper({parts.control, speaker, parts.idle.standby, parts.idle.power,
              parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
