// uses-cert: stamp-file GOLD DA20-AAC9-8161-96B8
/// @file
/// Carries out the path commands on the running program.

#include "dsp/path_controls.hpp"

#include "dsp/ducking.hpp"
#include "dsp/output_mute.hpp"
#include "dsp/run_change.hpp"
#include "dsp/source_trims.hpp"
#include "dsp/test_signal_control.hpp"
#include "dsp/toslink_delay_control.hpp"

namespace dsp {

// uses-cert: stamp GOLD 607A-A822-B756-1135
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD E81C-4A15-FD35-051A
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state).transform(
        [this, &wanted] { state_.output = wanted.state; });
}

// uses-cert: stamp GOLD 3BBF-6E6F-6DD8-349A
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return SourceTrims{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 02F1-0A2C-35BB-F2EC
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD C9B4-AC51-5532-0D47
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal).transform(
        [this, &wanted] { state_.signal = wanted.signal; });
}

// uses-cert: stamp GOLD 8C57-9FD5-8B17-5BF6
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
