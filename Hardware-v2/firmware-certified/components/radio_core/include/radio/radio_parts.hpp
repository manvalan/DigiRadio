// uses-cert: stamp-file GOLD D03B-52F2-2A0F-BF75
/// @file
/// What a RadioService is given.
#pragma once

#include "radio/alive.hpp"
#include "radio/analog_window.hpp"
#include "radio/boot_loader.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/flash_reader.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Collaborators of the service. All must outlive it. Only the task that
/// runs the service may use the loader, the transport and the waiter.
// uses-cert: stamp GOLD BD11-D775-1A09-F065
struct RadioParts {
    /// Boot of the chip.
    BootLoader& loader;
    /// Commands to the chip.
    SiTransport& transport;
    /// Wait for the end of a tune.
    StcWaiter& stc;
    /// The image store.
    const IFlashReader& flash;
    /// The power-on of the analog section; the loader and the transport
    /// reach the chip through gates on this same window.
    AnalogWindow& window;
    /// Watchdog of the task.
    IAlive& alive;
    /// The crystal values in use; the loader boots with them.
    const CrystalSettings& crystal;
};

}  // namespace radio
