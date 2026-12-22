// uses-cert: stamp-file GOLD 4784-484C-F531-B5F4
/// @file
/// Registration, heartbeats and stuck-task query of the heartbeat monitor.

#include "boot/heartbeat_monitor.hpp"

#include <mutex>

namespace boot {

// uses-cert: stamp GOLD B17A-ED6D-4C62-F800
std::expected<void, MonitorError> HeartbeatMonitor::registerTask(
    TaskId task, core::Instant<core::ms> now) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (findEntry(task).has_value()) {
        return std::unexpected(MonitorError::AlreadyRegistered);
    }
    if (count_ == kMaxSupervisedTasks) {
        return std::unexpected(MonitorError::TableFull);
    }
    entries_[count_] = Entry{task, now};
    ++count_;
    return {};
}

// uses-cert: stamp GOLD E345-9EE3-4135-D9B9
std::expected<void, MonitorError> HeartbeatMonitor::beat(
    TaskId task, core::Instant<core::ms> now) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::unexpected(MonitorError::UnknownTask);
    }
    entries_[*position].lastBeat = now;
    return {};
}

// uses-cert: stamp GOLD DCB8-2E60-215A-54FD
bool HeartbeatMonitor::anyStuck(core::Instant<core::ms> now) const noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    for (std::size_t position = 0; position < count_; ++position) {
        // Signed: a beat newer than now is silence below zero.
        if (now - entries_[position].lastBeat > kHeartbeatTimeout) {
            return true;
        }
    }
    return false;
}

// uses-cert: stamp GOLD 8E3D-34BF-43DE-297A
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
