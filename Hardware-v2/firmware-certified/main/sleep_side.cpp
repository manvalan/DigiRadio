// uses-cert: stamp-file GOLD 9901-9AC9-ABFA-97EA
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

// uses-cert: stamp GOLD A056-2CC2-0D10-A826
SleepSide::SleepSide(
    const SleepSources& sources, ListenSide& listening) noexcept
    : desk(sources.analog),
      output(sources.volume, sources.standby, sources.analog, sources.view),
      ending({listening.starter, listening.quiet}),
      runner(desk, output, ending),
      paced(runner, svc::kSleepTickPeriod)
{
}

}  // namespace firmware
