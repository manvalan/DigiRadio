// uses-cert: stamp-file GOLD 5B67-3D9C-8FF0-BB24
/// @file
/// The starter of what comes up with the network, over fake task seams, and
/// an application server that records its starts.
#pragma once

#include <cstddef>
#include <expected>

#include "boot/heartbeat_monitor.hpp"
#include "boot/http_listener.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/permanent_run.hpp"
#include "fake_timing_apis.hpp"
#include "roaming_side.hpp"
#include "shell_test_constants.hpp"

namespace up_test {

/// Work that counts its ticks.
// uses-cert: stamp GOLD 4B6B-5832-CD39-41FA
class CountingWork final : public core::IPeriodic {
public:
    /// Counts the tick.
    // uses-cert: stamp GOLD 5A65-52EC-A8F4-FCC5
    void tick(core::Instant<core::ms>) override { ++ticks_; }

    /// Ticks so far.
    // uses-cert: stamp GOLD 81A4-7D03-016A-D53F
    [[nodiscard]] std::size_t ticks() const noexcept { return ticks_; }

private:
    std::size_t ticks_ = 0;
};

/// The fakes the Wi-Fi task runs on.
// uses-cert: stamp GOLD C0BD-A7F0-6E92-4C0A
struct TaskFakes {
    boot_shell_test::FakeEspTaskApi tasks;
    boot_shell_test::FakeTimeline timeline;
    boot::HeartbeatMonitor monitor;
    boot_shell::PermanentRun run;
};

/// Whether the application server may start.
enum class ServerHealth { Sound, Broken };

/// Application server that counts its starts and notes whether the Wi-Fi
/// task was already there.
// uses-cert: stamp GOLD 3AD4-9C01-B92C-E248
class RecordingServer final : public boot::IHttpListener {
public:
    /// Watches the task seam, which must outlive it.
    // uses-cert: stamp GOLD 3311-BCF4-B7A3-BA33
    explicit RecordingServer(
        const boot_shell_test::FakeEspTaskApi& tasks) noexcept
        : tasks_(tasks)
    {
    }

    /// Makes every later start fail or succeed.
    // uses-cert: stamp GOLD E451-3667-B3D7-19C2
    void set(ServerHealth health) noexcept { health_ = health; }

    /// Counts the start.
    // uses-cert: stamp GOLD C93F-F692-0EE1-6AF0
    std::expected<void, boot::BootError> start() override
    {
        ++starts_;
        afterTask_ = tasks_.started().has_value();
        if (health_ == ServerHealth::Broken) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
        return {};
    }

    /// Starts asked so far.
    // uses-cert: stamp GOLD C0DA-723B-52B0-951D
    [[nodiscard]] std::size_t starts() const noexcept { return starts_; }

    /// Whether the task was started at the last start of the server.
    // uses-cert: stamp GOLD 8614-B250-81B1-B522
    [[nodiscard]] bool afterTask() const noexcept { return afterTask_; }

private:
    const boot_shell_test::FakeEspTaskApi& tasks_;
    ServerHealth health_ = ServerHealth::Sound;
    std::size_t starts_ = 0;
    bool afterTask_ = false;
};

/// The starter over a gate and a task on fakes, with its application server
/// and the status it publishes to.
// uses-cert: stamp GOLD 248B-B032-91B0-75F1
struct StarterRig {
    CountingWork work;
    setup_ap::DormantPeriodic gate{work};
    TaskFakes fakes;
    boot_shell::PeriodicTask task{
        fakes.tasks,
        boot_shell::PeriodicParts{work, fakes.monitor, fakes.timeline,
                                  fakes.timeline, fakes.run},
        boot_shell::PeriodicPlan{
            boot::TaskId::Wifi, boot_shell_test::kTestTaskName,
            boot_shell_test::kTestStackWords,
            boot_shell_test::kTestPriority, boot_shell_test::kTestPeriod}};
    firmware::NetworkUpStarter starter{gate, task};
    RecordingServer server{fakes.tasks};
};

}  // namespace up_test
