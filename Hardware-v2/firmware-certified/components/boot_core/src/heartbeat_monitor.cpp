// uses-cert: stamp-file GOLD 2204-40CE-B048-652B
/// @file
/// Registration, heartbeats and stuck-task query of the heartbeat monitor.

#include "boot/heartbeat_monitor.hpp"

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

// uses-cert: stamp GOLD 7E41-49A6-CB4E-CE56
std::expected<void, MonitorError> HeartbeatMonitor::registerTask(
    TaskId task, std::uint32_t nowMs) noexcept
{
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

// uses-cert: stamp GOLD C88F-E43D-EA27-88C6
std::expected<void, MonitorError> HeartbeatMonitor::beat(
    TaskId task, std::uint32_t nowMs) noexcept
{
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::unexpected(MonitorError::UnknownTask);
    }
    entries_[*position].lastBeatMs = nowMs;
    return {};
}

// uses-cert: stamp GOLD E7DF-57DE-5B0F-50F1
bool HeartbeatMonitor::anyStuck(std::uint32_t nowMs) const noexcept
{
    for (std::size_t position = 0; position < count_; ++position) {
        if (silenceMs(nowMs, entries_[position].lastBeatMs)
            > kHeartbeatTimeoutMs) {
            return true;
        }
    }
    return false;
}

// uses-cert: stamp GOLD F3AA-4B2A-0DF1-B873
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
