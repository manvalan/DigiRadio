// uses-cert: stamp-file GOLD 525D-FE57-2AED-4AE9
/// @file
/// Registration, heartbeats and stuck-task query of the heartbeat monitor.

#include "boot/heartbeat_monitor.hpp"

#include <algorithm>
#include <mutex>

namespace boot {

// uses-cert: stamp GOLD ADAE-8659-C24D-4D26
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

// uses-cert: stamp GOLD 5B60-53E2-E743-C067
std::expected<void, MonitorError> HeartbeatMonitor::beat(
    TaskId task, core::Instant<core::ms> now) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::unexpected(MonitorError::UnknownTask);
    }
    Entry& entry = entries_[*position];
    const core::Delay<core::ms> silence = now - entry.lastBeat;
    entry.longest = std::max(entry.longest.value_or(silence), silence);
    entry.lastBeat = now;
    return {};
}

// uses-cert: stamp GOLD CF07-F30F-41EF-1B3A
std::optional<core::Delay<core::ms>> HeartbeatMonitor::longestSilence(
    TaskId task) const noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<std::size_t> position = findEntry(task);
    if (!position.has_value()) {
        return std::nullopt;
    }
    return entries_[*position].longest;
}

// uses-cert: stamp GOLD 6770-FA06-2717-2D3A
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

// uses-cert: stamp GOLD 60DB-0011-EEFB-09DF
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
