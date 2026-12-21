// uses-cert: stamp-file GOLD 7E44-51CD-FB71-F5BB
/// @file
/// Heartbeat monitor that detects a boot task that has stopped running.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "boot/boot_constants.hpp"

namespace boot {

/// Places of the heartbeat table, one for the cycle of each service.
enum class SupervisedTask : std::uint8_t {
    Confirm = 1,
    Wifi,
    Ble,
    Radio,
    Dsp,
    Bt,
    Output,
};

static_assert(static_cast<std::size_t>(SupervisedTask::Output)
                  < kMaxSupervisedTasks,
              "every supervised task must have a place in the table");

/// Reasons why a supervision call is refused.
enum class MonitorError { TableFull, AlreadyRegistered, UnknownTask };

/// Watches a fixed number of tasks. A task that stops beating for longer
/// than kHeartbeatTimeoutMs is stuck. The table never allocates memory. One
/// monitor is shared by the tasks that beat and the task that watches, so
/// every public call holds the mutex while it reads or writes the table.
// uses-cert: stamp GOLD EAAD-91EE-512D-0A2D
class HeartbeatMonitor {
public:
    /// Starts supervising a task; its timeout counts from nowMs.
    [[nodiscard]] std::expected<void, MonitorError> registerTask(
        SupervisedTask task, std::uint32_t nowMs) noexcept;

    /// Records a heartbeat of a supervised task.
    [[nodiscard]] std::expected<void, MonitorError> beat(
        SupervisedTask task, std::uint32_t nowMs) noexcept;

    /// True when some supervised task has been silent past the timeout.
    [[nodiscard]] bool anyStuck(std::uint32_t nowMs) const noexcept;

private:
    /// Last heartbeat of one supervised task.
    // uses-cert: stamp GOLD 7C9A-5B2D-187D-8752
    struct Entry {
        /// Task this entry supervises.
        SupervisedTask task;
        /// Uptime of the last heartbeat, or of the registration.
        std::uint32_t lastBeatMs;
    };

    [[nodiscard]] std::optional<std::size_t> findEntry(
        SupervisedTask task) const noexcept;

    /// Guards the table, which the beating and the watching tasks share.
    mutable std::mutex mutex_;
    std::array<Entry, kMaxSupervisedTasks> entries_{};
    std::size_t count_ = 0;
};

}  // namespace boot
