// uses-cert: stamp-file GOLD DC51-DD66-3915-EDB1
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

// uses-cert: stamp GOLD 2ED2-7FDD-F78C-950E
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD CD3A-2FD0-1500-365B
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state);
}

// uses-cert: stamp GOLD 88A9-8864-669C-4E47
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return SourceTrims{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 1604-4463-00FE-3E5A
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 6E2A-1A83-6ED4-69B3
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD 8393-AB39-BA71-C358
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
