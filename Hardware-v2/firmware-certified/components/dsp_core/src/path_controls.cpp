// uses-cert: stamp-file GOLD 06B9-177B-4BC0-E631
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

// uses-cert: stamp GOLD 434E-0776-006F-2141
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD F8B1-1786-66C6-91A9
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state);
}

// uses-cert: stamp GOLD 23AA-E7A1-B27F-033A
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return SourceTrims{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 3142-125B-2CDA-CF73
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 7353-E4E2-574D-E92E
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD C35F-525C-2342-4939
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
