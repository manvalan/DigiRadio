// uses-cert: stamp-file GOLD 8CDA-81D8-963C-904D
/// @file
/// Read-only view of what must hold before the I2S link may open.
#pragma once

namespace aio {

/// Conditions owned by other parts of the firmware.
// uses-cert: stamp GOLD F9EF-5C13-41BD-31E8
class II2sPreconditions {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~II2sPreconditions() = default;

    /// True when the board option lets the ESP32 use its I2S.
    [[nodiscard]] virtual bool optionEnabled() const = 0;

    /// True when the DSP runs, so the bus has its clock.
    [[nodiscard]] virtual bool dspRunning() const = 0;

protected:
    /// Only concrete adapters are built.
    II2sPreconditions() = default;
    II2sPreconditions(const II2sPreconditions&) = delete;
    II2sPreconditions& operator=(const II2sPreconditions&) = delete;
};

}  // namespace aio
