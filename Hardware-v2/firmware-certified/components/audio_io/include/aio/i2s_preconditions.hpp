// uses-cert: stamp-file GOLD 44D2-7BFF-DC78-02B2
/// @file
/// Read-only view of what must hold before the I2S link may open.
#pragma once

#include "core/power_epoch.hpp"

namespace aio {

/// Conditions owned by other parts of the firmware.
// uses-cert: stamp GOLD BC56-2A4A-7F94-9F60
class II2sPreconditions {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~II2sPreconditions() = default;

    /// True when the board option lets the ESP32 use its I2S.
    [[nodiscard]] virtual bool optionEnabled() const = 0;

    /// True when the DSP runs, so the bus has its clock.
    [[nodiscard]] virtual bool dspRunning() const = 0;

    /// The power-up the analog supply is at: it differs after the supply was
    /// cut and raised again. Read before dspRunning(), so that a supply
    /// raised in between shows at the next look.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;

protected:
    /// Only concrete adapters are built.
    II2sPreconditions() = default;
    II2sPreconditions(const II2sPreconditions&) = delete;
    II2sPreconditions& operator=(const II2sPreconditions&) = delete;
};

}  // namespace aio
