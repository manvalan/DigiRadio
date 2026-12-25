// uses-cert: stamp-file GOLD E920-FE9A-ACAA-574A
/// @file
/// Carries out the path commands on the running program.

#include "dsp/path_controls.hpp"

#include "dsp/ducking.hpp"
#include "dsp/output_mute.hpp"
#include "dsp/run_change.hpp"
#include "dsp/test_signal_control.hpp"
#include "dsp/toslink_delay_control.hpp"

namespace dsp {

// uses-cert: stamp GOLD 98F3-1515-1AA3-7008
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD D951-231B-F113-7D3C
std::expected<MixerChipState, DspError> PathControls::mixerChipState() const
{
    return requireRunning(probe_).and_then(
        [this] { return readMixerChipState(bus_, desk_.levels()); });
}

// uses-cert: stamp GOLD D40F-AA47-DD87-C660
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state);
}

// uses-cert: stamp GOLD 775F-9E10-C856-4B99
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return desk_.trim(wanted);
}

// uses-cert: stamp GOLD DCE6-A69A-C46D-6CEC
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 416B-F8BD-9896-0A8F
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD EDCB-BE74-214C-3C24
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
