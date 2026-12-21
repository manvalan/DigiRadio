// uses-cert: stamp-file GOLD DB04-5C66-34A1-4528
/// @file
/// What a RadioService is given.
#pragma once

#include "radio/alive.hpp"
#include "radio/analog_state.hpp"
#include "radio/boot_loader.hpp"
#include "radio/flash_reader.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Collaborators of the service. All must outlive it. Only the task that
/// runs the service may use the loader, the transport and the waiter.
// uses-cert: stamp GOLD B8D0-EE91-0ACE-BA38
struct RadioParts {
    /// Boot of the chip.
    BootLoader& loader;
    /// Commands to the chip.
    SiTransport& transport;
    /// Wait for the end of a tune.
    StcWaiter& stc;
    /// The image store.
    const IFlashReader& flash;
    /// The analog section.
    const IAnalogState& analog;
    /// Watchdog of the task.
    IAlive& alive;
};

}  // namespace radio
