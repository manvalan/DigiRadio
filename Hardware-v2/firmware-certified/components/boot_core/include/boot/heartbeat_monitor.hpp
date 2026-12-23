// uses-cert: stamp-file GOLD 1903-02FF-0F13-1D10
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
#include "core/point.hpp"

namespace boot {

/// Places of the heartbeat table, one for the cycle of each service.
enum class TaskId : std::uint8_t {
    Confirm = 1,
    Wifi,
    Ble,
    Radio,
    Dsp,
    Bt,
    Output,
    Services,
    Fs,
};

static_assert(static_cast<std::size_t>(TaskId::Fs)
                  < kMaxSupervisedTasks,
              "every supervised task must have a place in the table");

/// Reasons why a supervision call is refused.
enum class MonitorError { TableFull, AlreadyRegistered, UnknownTask };

/// Watches a fixed number of tasks. A task that stops beating for longer
/// than kHeartbeatTimeout is stuck. The table never allocates memory. One
/// monitor is shared by the tasks that beat and the task that watches, so
/// every public call holds the mutex while it reads or writes the table.
// uses-cert: stamp GOLD 155A-6B90-E898-646F
class HeartbeatMonitor {
public:
    /// Starts supervising a task; its timeout counts from now.
    [[nodiscard]] std::expected<void, MonitorError> registerTask(
        TaskId task, core::Instant<core::ms> now) noexcept;

    /// Records a heartbeat of a supervised task.
    [[nodiscard]] std::expected<void, MonitorError> beat(
        TaskId task, core::Instant<core::ms> now) noexcept;

    /// The longest time a task went between two beats, the first one
    /// counted from its registration. Empty before its first beat, and for
    /// a task that is not supervised. A query only.
    [[nodiscard]] std::optional<core::Delay<core::ms>> longestSilence(
        TaskId task) const noexcept;

    /// True when some supervised task has been silent past the timeout.
    [[nodiscard]] bool anyStuck(core::Instant<core::ms> now) const noexcept;

private:
    /// Last heartbeat of one supervised task.
    // uses-cert: stamp GOLD 8B5B-EB33-23F7-CD94
    struct Entry {
        /// Task this entry supervises.
        TaskId task;
        /// Instant of the last heartbeat, or of the registration.
        core::Instant<core::ms> lastBeat{core::Delay<core::ms>{0}};
        /// Longest silence that a beat has ended.
        std::optional<core::Delay<core::ms>> longest{};
    };

    [[nodiscard]] std::optional<std::size_t> findEntry(
        TaskId task) const noexcept;

    /// Guards the table, which the beating and the watching tasks share.
    mutable std::mutex mutex_;
    std::array<Entry, kMaxSupervisedTasks> entries_{};
    std::size_t count_ = 0;
};

}  // namespace boot
