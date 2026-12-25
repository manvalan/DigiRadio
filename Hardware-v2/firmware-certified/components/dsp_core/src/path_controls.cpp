// uses-cert: stamp-file GOLD 5DC7-CF7A-EB41-A420
/// @file
/// Carries out the path commands on the running program.

#include "dsp/path_controls.hpp"

#include "dsp/ducking.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/output_mute.hpp"
#include "dsp/run_change.hpp"
#include "dsp/test_signal_control.hpp"
#include "dsp/toslink_delay_control.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3241-6BFC-4180-234A
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 90AE-9968-5A9C-20E2
std::expected<MixerChipState, DspError> PathControls::mixerChipState() const
{
    return requireRunning(probe_).and_then(
        [this] { return readMixerChipState(bus_, desk_.levels()); });
}

// uses-cert: stamp GOLD 26E2-1027-91B6-2699
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state).transform(
        [this, &wanted] { noteSpeakerMute(wanted.state); });
}

// uses-cert: stamp GOLD B118-B3DC-CACA-1107
void PathControls::noteSpeakerMute(MuteState state)
{
    auto speaker = desk_.scene().output(MixerOutput::BtSpeaker);
    speaker.mute = state;
    desk_.adopt(
        *desk_.scene().withOutput(MixerOutput::BtSpeaker, speaker));
}

// uses-cert: stamp GOLD AB20-2435-8055-CF6D
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return desk_.trim(wanted);
}

// uses-cert: stamp GOLD 9B32-3239-832F-038C
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 390C-C309-BC8D-164C
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD 80F9-8F7D-249B-69DC
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
