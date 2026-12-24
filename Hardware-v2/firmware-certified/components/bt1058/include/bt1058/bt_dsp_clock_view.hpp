// uses-cert: stamp-file GOLD 7869-61A8-359E-0D6E
/// @file
/// Whether the DSP gives the module its audio clock, only looked at.
#pragma once

namespace bt1058 {

/// The clock of the audio input of the module, as the DSP gives it.
enum class DspClock {
    /// The DSP is not downloaded and running: the module has no clock.
    Absent,
    /// The program is downloaded and the core runs.
    Running,
};

/// Read-only view of that clock. The settings of the module are aligned, and
/// the module rebooted, only while it is Running.
// uses-cert: stamp GOLD 409E-5C85-4B0C-8A6E
class IBtDspClockView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IBtDspClockView() = default;

    /// The clock of now.
    [[nodiscard]] virtual DspClock dspClock() const = 0;
};

}  // namespace bt1058
