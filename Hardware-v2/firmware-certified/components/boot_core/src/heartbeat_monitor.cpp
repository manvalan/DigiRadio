// uses-cert: stamp-file GOLD 8366-540A-C2F6-4E8E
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

// uses-cert: stamp GOLD A3C9-52A5-44EF-E930
std::expected<void, MonitorError> HeartbeatMonitor::registerTask(
    TaskId task, std::uint32_t nowMs) noexcept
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

// uses-cert: stamp GOLD 6974-A39E-C79C-15ED
std::expected<void, MonitorError> HeartbeatMonitor::beat(
    TaskId task, std::uint32_t nowMs) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::unexpected(MonitorError::UnknownTask);
    }
    entries_[*position].lastBeatMs = nowMs;
    return {};
}

// uses-cert: stamp GOLD 8FBF-006C-F611-62C3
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

// uses-cert: stamp GOLD BD00-1340-397D-64CA
std::optional<std::size_t> HeartbeatMonitor::findEntry(
    TaskId task) const noexcept
{
    for (std::size_t position = 0; position < count_; ++position) {
        if (entries_[position].task == task) {
            return position;
        }
    }
    return std::nullopt;
}

}  // namespace boot
