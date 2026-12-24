// uses-cert: stamp-file GOLD 599D-7416-0AE4-5CD0
/// @file
/// Query that tells whether the DSP core is running, for any task.
#pragma once

namespace dsp {

/// Run state of the core, for the code that only needs to ask.
// uses-cert: stamp GOLD B76A-CA0B-BABD-6B58
class IDspRunState {
public:
    /// Lets the concrete query release its resources.
    virtual ~IDspRunState() = default;

    /// True only when the chip itself said lately that the core runs. It
    /// never uses the bus.
    [[nodiscard]] virtual bool running() const = 0;
};

}  // namespace dsp
