// uses-cert: stamp-file GOLD B185-A6F0-940E-E498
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
// uses-cert: stamp GOLD 232E-F640-32D9-37E7
class IBtDspClockView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IBtDspClockView() = default;

    /// The clock of now.
    [[nodiscard]] virtual DspClock dspClock() const = 0;
};

}  // namespace bt1058
