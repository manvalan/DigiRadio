// uses-cert: stamp-file GOLD 74F8-8C44-EBBC-C636
/// @file
/// The sleep timer over its parts.
#include "sleep_side.hpp"

#include "audio_wiring.hpp"
#include "svc/sleep_constants.hpp"

namespace firmware {

// uses-cert: stamp GOLD EBBE-210C-96BC-5445
SleepSources sleepSourcesOf(
    AudioSide& audio, const svc::IAnalogStatus& analog) noexcept
{
    return {audio.dsp.exchange.sources.volume,
            audio.services.listening.standby, analog,
            audio.services.library.playback};
}

// uses-cert: stamp GOLD EDD7-04E2-C20E-4C8A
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
