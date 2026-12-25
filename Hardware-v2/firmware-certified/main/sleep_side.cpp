// uses-cert: stamp-file GOLD 9CA4-13C7-024E-F8A2
/// @file
/// The sleep timer over its parts.
#include "sleep_side.hpp"

#include "audio_wiring.hpp"
#include "svc/sleep_constants.hpp"

namespace firmware {

// uses-cert: stamp GOLD 6317-A4A5-1D64-E6F3
SleepSources sleepSourcesOf(
    AudioSide& audio, const svc::IAnalogStatus& analog) noexcept
{
    return {audio.dsp.exchange.sources.volume,
            audio.services.listening.standby, analog,
            audio.services.library.playback};
}

// uses-cert: stamp GOLD B252-F065-E805-396B
SleepSide::SleepSide(const SleepSources& sources, ListenSide& listening,
                     svc::SleepDesk& mailbox) noexcept
    : desk(mailbox),
      output(sources.volume, sources.standby, sources.analog, sources.view),
      ending({listening.starter, listening.quiet}),
      runner(desk, output, ending),
      paced(runner, svc::kSleepTickPeriod)
{
}

}  // namespace firmware
