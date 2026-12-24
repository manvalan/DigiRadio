// uses-cert: stamp-file GOLD B50C-EE39-DC96-B809
/// @file
/// A supervised task that does one piece of work once per period: it beats
/// its heartbeat and ticks the work with the uptime of the period.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/delay.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "core/monotonic_clock.hpp"
#include "core/periodic.hpp"

namespace boot_shell {

/// Collaborators of the task, passed as one object. All of them must outlive
/// the task.
// uses-cert: stamp GOLD E1B5-8E20-5A58-A932
struct PeriodicParts {
    /// Work ticked at each period.
    core::IPeriodic& work;
    /// Heartbeat monitor where the task beats.
    boot::HeartbeatMonitor& monitor;
    /// Clock that gives the instant of each period.
    const core::IMonotonicClock& clock;
    /// Wait between two periods.
    boot::IDelay& delay;
    /// Stop condition of the loop; the board's never stops it.
    const boot::IRunCondition& run;
};

/// Identity, size and period of the task.
// uses-cert: stamp GOLD 8E52-5DAC-F5BE-0A01
struct PeriodicPlan {
    /// Identity under which the task beats in the heartbeat monitor.
    boot::TaskId id;
    /// Name that identifies the task in the logs.
    const char* name;
    /// Stack of the task, in words of the target.
    std::uint32_t stackWords;
    /// Scheduling priority of the task.
    std::uint32_t priority;
    /// Wait between two periods.
    core::Delay<core::ms> period;
};

/// Runs the periodic loop as a task of the system. The loop ends only when
/// its stop condition does; a task that ends parks itself, never returns.
// uses-cert: stamp GOLD E4B5-3B93-B162-FA8F
class PeriodicTask final {
public:
    /// Starts the task through the given seam, with the given collaborators.
    PeriodicTask(IEspTaskApi& tasks, PeriodicParts parts,
                 PeriodicPlan plan) noexcept;

    /// Registers the task for heartbeats and creates it on the system.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// Runs one period after another until the stop condition asks to stop.
    void runPeriods();

private:
    /// Entry point the system calls with this task as the context.
    static void entry(void* context);

    /// One period: beat, then the work.
    void tick();

    /// Description of the system task that runs this loop.
    [[nodiscard]] TaskSpec spec() noexcept;

    IEspTaskApi& tasks_;
    PeriodicParts parts_;
    PeriodicPlan plan_;
};

}  // namespace boot_shell
