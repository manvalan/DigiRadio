// uses-cert: stamp-file GOLD 5CC5-9046-1F33-C729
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

// uses-cert: stamp GOLD 8375-0C18-594A-2EEC
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD FC4B-FCA2-6B59-DD4A
std::expected<MixerChipState, DspError> PathControls::mixerChipState() const
{
    return requireRunning(probe_).and_then(
        [this] { return readMixerChipState(bus_, desk_.levels()); });
}

// uses-cert: stamp GOLD 8F63-BB78-5E78-B633
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state).transform(
        [this, &wanted] { noteSpeakerMute(wanted.state); });
}

// uses-cert: stamp GOLD 9C23-681D-B543-C38F
void PathControls::noteSpeakerMute(MuteState state)
{
    auto speaker = desk_.scene().output(MixerOutput::BtSpeaker);
    speaker.mute = state;
    desk_.adopt(
        *desk_.scene().withOutput(MixerOutput::BtSpeaker, speaker));
}

// uses-cert: stamp GOLD 0FED-57C7-2D90-4ECB
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return desk_.trim(wanted);
}

// uses-cert: stamp GOLD 95A2-E289-9905-54BD
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD C806-AA82-A397-757A
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD 3B1E-C741-25B8-6722
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    const auto done =
        ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
    if (done) {
        kept_ = Kept{wanted.delay, false};
    }
    return done;
}

// uses-cert: stamp GOLD 2578-128F-3847-4133
void PathControls::forget() noexcept
{
    if (kept_) {
        kept_->stale = true;
    }
}

// uses-cert: stamp GOLD F725-2E8B-7873-EC53
std::expected<void, DspError> PathControls::reapply()
{
    if (!kept_ || !kept_->stale) {
        return {};
    }
    return apply(SetToslinkDelay{kept_->delay});
}

}  // namespace dsp
