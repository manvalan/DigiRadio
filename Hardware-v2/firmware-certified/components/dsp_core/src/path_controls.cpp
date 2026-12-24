// uses-cert: stamp-file GOLD CA21-6AD7-FDB0-4156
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

// uses-cert: stamp GOLD 1CDB-FBED-1885-5D44
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 2FCD-0ADE-3841-55D1
std::expected<MixerChipState, DspError> PathControls::mixerChipState() const
{
    return requireRunning(probe_).and_then(
        [this] { return readMixerChipState(bus_); });
}

// uses-cert: stamp GOLD 60F3-616D-30A4-14F6
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return OutputMute{writer_}.set(wanted.state);
}

// uses-cert: stamp GOLD 1939-821F-BF7F-CB6B
std::expected<void, DspError> PathControls::apply(const SetSourceTrim& wanted)
{
    return SourceTrims{writer_}.set(wanted);
}

// uses-cert: stamp GOLD BAE0-5DF3-9D60-E7E2
std::expected<void, DspError> PathControls::apply(const SetDucking& wanted)
{
    return Ducking{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 44E2-8A0B-E41E-9CCC
std::expected<void, DspError> PathControls::apply(
    const SelectTestSignal& wanted)
{
    return TestSignalControl{writer_}.select(wanted.signal);
}

// uses-cert: stamp GOLD 690D-566F-82A6-757A
std::expected<void, DspError> PathControls::apply(
    const SetToslinkDelay& wanted)
{
    return ToslinkDelayControl{writer_, silent_}.set(wanted.delay);
}

}  // namespace dsp
