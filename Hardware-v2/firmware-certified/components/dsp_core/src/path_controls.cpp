// uses-cert: stamp-file GOLD D569-F54B-41CA-64CA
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

// uses-cert: stamp GOLD 2D3F-E3F5-E052-6F1E
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 3BBC-B819-84BD-26CE
std::expected<MixerChipState, DspError> PathControls::mixerChipState() const
{
    return requireRunning(probe_).and_then(
        [this] { return readMixerChipState(bus_); });
}

// uses-cert: stamp GOLD F4D6-A551-5463-06E6
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state);
}

// uses-cert: stamp GOLD 3486-A027-CA52-AE34
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return SourceTrims{writer_}.set(wanted);
}

// uses-cert: stamp GOLD D2EB-FC7E-2EE0-2109
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD B6DC-BBF7-F060-608C
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD 71D1-0728-3442-278F
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
