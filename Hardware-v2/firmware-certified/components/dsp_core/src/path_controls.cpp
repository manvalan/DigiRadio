// uses-cert: stamp-file GOLD 4EA1-390D-03CA-84B3
/// @file
/// Carries out the path commands on the running program.

#include "dsp/path_controls.hpp"

#include "dsp/run_change.hpp"

namespace dsp {

// uses-cert: stamp GOLD 18FD-9CAA-FD2A-59EF
std::expected<void, DspError> PathControls::run(const PathCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 35C6-1A8F-D73C-B977
std::expected<void, DspError> PathControls::apply(const SetOutputMute& wanted)
{
    return outputMute_.set(wanted.state);
}

}  // namespace dsp
