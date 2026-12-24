// uses-cert: stamp-file GOLD CABD-EDBE-B0C7-59AB
/// @file
/// The confirm task of the board: once per period it beats its heartbeat,
/// asks the application to decide on the image.
#pragma once

#include <expected>

#include "boot/application.hpp"
#include "boot/boot_error.hpp"
#include "boot/delay.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// Collaborators of the confirm task, passed as one object. All of them must
/// outlive the task.
// uses-cert: stamp GOLD 2E78-9E72-D6C3-5BDD
struct ConfirmTaskParts {
    /// Application that decides on the running image.
    boot::Application& app;
    /// Heartbeat monitor where the task beats.
    boot::HeartbeatMonitor& monitor;
    /// Clock that gives the instant of each period.
    const core::IMonotonicClock& clock;
    /// Wait between two periods.
    boot::IDelay& delay;
    /// Stop condition of the loop; the board's never stops it.
    const boot::IRunCondition& run;
};

/// Runs the confirm loop as a task of the system. The loop ends only when its
/// stop condition does; a task that ends parks itself rather than returning.
// uses-cert: stamp GOLD 8184-7D70-3FF9-2AA7
class ConfirmTask final {
public:
    /// Starts the task through the given seam, with the given collaborators.
    ConfirmTask(IEspTaskApi& tasks, ConfirmTaskParts parts) noexcept;

    /// Registers the task for heartbeats and creates it on the system.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// Runs one period after another until the stop condition asks to stop.
    void runPeriods();

private:
    /// Entry point the system calls with this task as the context.
    static void entry(void* context);

    /// One period: beat, then the application's decision.
    void tick();

    /// Description of the system task that runs this loop.
    [[nodiscard]] TaskSpec spec() noexcept;

    IEspTaskApi& tasks_;
    ConfirmTaskParts parts_;
};

}  // namespace boot_shell
