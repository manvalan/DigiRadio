// uses-cert: stamp-file GOLD 4FE3-69F4-8134-6968
/// @file
/// The sleep timer over its parts.
#include "sleep_side.hpp"

#include "audio_wiring.hpp"
#include "svc/sleep_constants.hpp"

namespace firmware {

// uses-cert: stamp GOLD CFCC-59DB-066C-3A62
SleepSources sleepSourcesOf(
    AudioSide& audio, const svc::IAnalogStatus& analog) noexcept
{
    return {audio.dsp.exchange.sources.volume,
            audio.services.listening.standby, analog,
            audio.services.library.playback,
            audio.dsp.exchange.gate.fading};
}

// uses-cert: stamp GOLD A724-E64F-F1C3-170D
SleepSide::SleepSide(const SleepSources& sources, ListenSide& listening,
                     svc::SleepDesk& mailbox) noexcept
    : desk(mailbox),
      output(sources.volume, sources.standby, sources.analog, sources.view),
      ending({listening.starter, listening.quiet}),
      runner(desk, output, ending, sources.fading),
      paced(runner, svc::kSleepTickPeriod)
{
}

}  // namespace firmware
