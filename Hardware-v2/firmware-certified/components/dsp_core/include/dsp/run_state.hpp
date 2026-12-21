// uses-cert: stamp-file GOLD 55BB-B7B3-C871-1E55
/// @file
/// Query that tells whether the DSP core is running.
#pragma once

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

}  // namespace dsp
