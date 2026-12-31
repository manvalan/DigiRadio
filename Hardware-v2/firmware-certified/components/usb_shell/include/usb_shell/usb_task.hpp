// uses-cert: stamp-file GOLD 383D-91C7-861E-D707
/// @file
/// The USB task.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/delay.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "core/monotonic_clock.hpp"
#include "core/periodic.hpp"

namespace usb_shell {

/// What the task runs with. All of it outlives the task.
// uses-cert: stamp GOLD 5509-9814-3C25-DDF7
struct UsbTaskParts {
    /// The round: UsbUpkeep.
    core::IPeriodic& work;
    /// The instant of each round.
    const core::IMonotonicClock& clock;
    /// The wait between two rounds.
    boot::IDelay& delay;
    /// Stop condition; the board's never stops it.
    const boot::IRunCondition& run;
};

/// Runs a round every kUsbRoundPeriod. It beats no heartbeat on purpose:
/// the confirmation of the image never depends on the USB, and a round
/// may wait 1.5 s for the host to see the device leave.
// uses-cert: stamp GOLD A230-76B9-5353-434A
class UsbTask final {
public:
    /// Uses the seam and the parts, which must outlive the task.
    UsbTask(boot_shell::IEspTaskApi& tasks, const UsbTaskParts& parts) noexcept;

    /// Creates the task.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// Runs the rounds until the stop condition asks to stop.
    void run();

private:
    /// Entry point the system calls with this task as the context.
    static void entry(void* context);

    boot_shell::IEspTaskApi& tasks_;
    UsbTaskParts parts_;
};

}  // namespace usb_shell
