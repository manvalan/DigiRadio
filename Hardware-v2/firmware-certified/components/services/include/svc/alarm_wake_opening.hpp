// uses-cert: stamp-file GOLD 53C2-CFBA-85E0-8909
/// @file
/// Passes 4 to 6 of the wake sequence: the radio is woken quietly.
#pragma once

#include <optional>

#include "svc/alarm_wake_ports.hpp"
#include "svc/alarm_wake_step.hpp"
#include "svc/resume_ramp.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// What passes 4 to 6 act through. All of it outlives the opening.
// uses-cert: stamp GOLD 2A3F-83FF-7F9B-FDE4
struct WakeOpeningPorts {
    /// The climb of the resume, cancelled first.
    IResumeRamp& ramp;
    /// Sets the volume.
    IVolume& volume;
    /// The volume as the DSP has it.
    const IWakeSound& sound;
    /// Lifts the standby.
    IAlarmWake& wake;
};

/// Cancels the climb of the resume, brings the volume down to the start of
/// the alarm ramp and only then wakes. Each phase can be asked again.
// uses-cert: stamp GOLD 3C51-2D23-6664-A875
class WakeOpening final {
public:
    /// The ports must outlive this.
    // uses-cert: stamp GOLD BB9C-9C1A-5817-813F
    explicit WakeOpening(const WakeOpeningPorts& ports) noexcept
        : ports_(ports) {}

    /// One round of Resume, Volume or Wake.
    [[nodiscard]] WakeResult advance(WakePhase phase);

private:
    /// Pass 5: never raises, and ends the alarm on an unknown volume.
    [[nodiscard]] WakeResult lower() const;

    /// Pass 6.
    [[nodiscard]] WakeResult wake() const;

    WakeOpeningPorts ports_;
};

}  // namespace svc
