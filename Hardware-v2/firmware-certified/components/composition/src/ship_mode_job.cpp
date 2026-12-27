// uses-cert: stamp-file GOLD 15F2-F3E5-CAAA-C09B
/// @file
/// The battery shutdown in the services loop.
#include "composition/ship_mode_job.hpp"

namespace composition {

// uses-cert: stamp GOLD 85E3-3E93-55B1-847C
void ShipModeJob::tick(core::Instant<core::ms> now)
{
    if (parts_.switched == ShipModeSwitch::Off) {
        return;
    }
    const bool idle = parts_.entry.state() == power::ShipState::Idle;
    const bool domainOff =
        parts_.control.state(now).state == power::AnalogState::Off;
    if (!idle || domainOff) {
        parts_.entry.step(now);
    }
    keepModem();
}

// uses-cert: stamp GOLD B4F1-DF09-78C0-F38E
void ShipModeJob::keepModem()
{
    const bool refused = parts_.entry.state() == power::ShipState::Refused;
    if (refused && !before_.has_value()) {
        saveModem();
    } else if (!refused && before_.has_value()) {
        restoreModem();
    }
}

// uses-cert: stamp GOLD 2EFF-BFD8-401C-FCAF
void ShipModeJob::saveModem()
{
    const auto now = parts_.modem.saving();
    if (now.has_value() &&
        parts_.modem.setSaving(boot::ModemSaving::Minimum).has_value()) {
        before_ = *now;
    }
}

// uses-cert: stamp GOLD 89DB-FBFE-043B-38C2
void ShipModeJob::restoreModem()
{
    if (parts_.modem.setSaving(*before_).has_value()) {
        before_.reset();
    }
}

}  // namespace composition
