// uses-cert: stamp-file GOLD DBC0-FBA7-31C3-5099
/// @file
/// Query that tells whether the DSP core is running, for any task.
#pragma once

namespace dsp {

/// Run state of the core, for the code that only needs to ask.
// uses-cert: stamp GOLD AFB9-33B2-F09D-3B0B
class IDspRunState {
public:
    /// Lets the concrete query release its resources.
    virtual ~IDspRunState() = default;

    /// True only when the chip itself said lately that the core runs. It
    /// never uses the bus.
    [[nodiscard]] virtual bool running() const = 0;
};

}  // namespace dsp
