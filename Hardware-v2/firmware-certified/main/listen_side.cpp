// uses-cert: stamp-file GOLD AD1D-CA86-B27C-3FCB
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

#include "audio_wiring.hpp"
#include "board_parts.hpp"

namespace firmware {

// uses-cert: stamp GOLD CAAC-1488-8C34-BCB7
ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const boot::IOtaState& update) noexcept
{
    return {uptime, audio.services.library.playback, power.dispatcher,
            power.side.control(), power.preference,
            {audio.services.listening.standby, power.status,
             power.side.battery(), update},
            audio.dsp.exchange.gate.stopping};
}

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 1923-4C2F-6B8D-8569
ListenSide::ListenSide(const ListenSideParts& parts,
                       svc::ISleepControl& sleep) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      quiet({parts.idle.standby, parts.dispatcher, parts.control,
             parts.stopping}),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, quiet}),
      stopper({starter, quiet, parts.dispatcher, parts.control, sleep}),
      keeper({parts.control, speaker, parts.idle.standby, parts.idle.power,
              parts.idle.battery, parts.idle.update},
             quiet)
{
}

}  // namespace firmware
