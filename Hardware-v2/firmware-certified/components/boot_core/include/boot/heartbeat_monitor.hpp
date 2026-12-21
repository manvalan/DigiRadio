// uses-cert: stamp-file GOLD 2693-C8D1-7839-8651
/// @file
/// Heartbeat monitor that detects a boot task that has stopped running.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "boot/boot_constants.hpp"

namespace boot {

/// Identity of a supervised task, chosen by the task that registers.
enum class TaskId : std::uint8_t {};

/// Reasons why a supervision call is refused.
enum class MonitorError { TableFull, AlreadyRegistered, UnknownTask };

/// Watches a fixed number of tasks. A task that stops beating for longer
/// than kHeartbeatTimeoutMs is stuck. The table never allocates memory.
// uses-cert: stamp GOLD 4D63-574A-F75B-994A
class HeartbeatMonitor {
public:
    /// Starts supervising a task; its timeout counts from nowMs.
    [[nodiscard]] std::expected<void, MonitorError> registerTask(
        TaskId task, std::uint32_t nowMs) noexcept;

    /// Records a heartbeat of a supervised task.
    [[nodiscard]] std::expected<void, MonitorError> beat(
        TaskId task, std::uint32_t nowMs) noexcept;

    /// True when some supervised task has been silent past the timeout.
    [[nodiscard]] bool anyStuck(std::uint32_t nowMs) const noexcept;

private:
    /// Last heartbeat of one supervised task.
    // uses-cert: stamp GOLD 494A-F0D6-42FA-CDFA
    struct Entry {
        /// Task this entry supervises.
        TaskId task;
        /// Uptime of the last heartbeat, or of the registration.
        std::uint32_t lastBeatMs;
    };

    [[nodiscard]] std::optional<std::size_t> findEntry(
        TaskId task) const noexcept;

    std::array<Entry, kMaxSupervisedTasks> entries_{};
    std::size_t count_ = 0;
};

}  // namespace boot
