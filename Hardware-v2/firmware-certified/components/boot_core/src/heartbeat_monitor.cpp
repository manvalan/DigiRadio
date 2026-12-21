// uses-cert: stamp-file GOLD 7372-073D-230D-4FD7
/// @file
/// Registration, heartbeats and stuck-task query of the heartbeat monitor.

#include "boot/heartbeat_monitor.hpp"

#include <mutex>

namespace boot {

namespace {

/// Milliseconds of silence since the last heartbeat. A clock that did not
/// move forward counts as no silence at all.
// uses-cert: stamp GOLD E8D2-3B75-F3CF-DE91
std::uint32_t silenceMs(std::uint32_t nowMs, std::uint32_t lastBeatMs) noexcept
{
    return nowMs >= lastBeatMs ? nowMs - lastBeatMs : 0;
}

}  // namespace

// uses-cert: stamp GOLD ED8C-D4AB-EA71-3B8E
std::expected<void, MonitorError> HeartbeatMonitor::registerTask(
    SupervisedTask task, std::uint32_t nowMs) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (findEntry(task).has_value()) {
        return std::unexpected(MonitorError::AlreadyRegistered);
    }
    if (count_ == kMaxSupervisedTasks) {
        return std::unexpected(MonitorError::TableFull);
    }
    entries_[count_] = Entry{task, nowMs};
    ++count_;
    return {};
}

// uses-cert: stamp GOLD FE18-9181-5DEC-7FED
std::expected<void, MonitorError> HeartbeatMonitor::beat(
    SupervisedTask task, std::uint32_t nowMs) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::unexpected(MonitorError::UnknownTask);
    }
    entries_[*position].lastBeatMs = nowMs;
    return {};
}

// uses-cert: stamp GOLD 7F64-7CDB-7F44-2B4D
bool HeartbeatMonitor::anyStuck(std::uint32_t nowMs) const noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    for (std::size_t position = 0; position < count_; ++position) {
        if (silenceMs(nowMs, entries_[position].lastBeatMs)
            > kHeartbeatTimeoutMs) {
            return true;
        }
    }
    return false;
}

// uses-cert: stamp GOLD EBCB-DA44-BC3F-DECA
std::optional<std::size_t> HeartbeatMonitor::findEntry(
    SupervisedTask task) const noexcept
{
    for (std::size_t position = 0; position < count_; ++position) {
        if (entries_[position].task == task) {
            return position;
        }
    }
    return std::nullopt;
}

}  // namespace boot
