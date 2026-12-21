// uses-cert: stamp-file GOLD B9D3-C4F7-DC11-C0AD
/// @file
/// Query that tells whether the DSP core is running.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Run state of the core, for the code that only needs to ask.
// uses-cert: stamp GOLD ADF1-70E7-473C-0694
class IDspRunState {
public:
    /// Lets the concrete query release its resources.
    virtual ~IDspRunState() = default;

    /// True only when the chip itself says that the core runs.
    [[nodiscard]] virtual bool running() const = 0;
};

/// The guard of every command: CoreNotRunning unless the core runs.
// uses-cert: stamp GOLD 4574-E13C-C89B-4CB9
[[nodiscard]] inline std::expected<void, DspError> requireRunning(
    const IDspRunState& runState)
{
    if (!runState.running()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

}  // namespace dsp
