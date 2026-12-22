// uses-cert: stamp-file GOLD A303-B90C-AB0B-2335
/// @file
/// Push and take of the fs jobs.
#include "storage_shell/freertos_fs_queue.hpp"

#include "freertos/task.h"
#include "storage_shell/delay_ticks.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 4493-4D1A-A2C4-DF57
FreeRtosFsQueue::FreeRtosFsQueue() noexcept
    : queue_{xQueueCreate(kFsQueueLength, sizeof(storage::FsJob))}
{
}

// uses-cert: stamp GOLD 3F32-E9FD-CAF6-F7D5
platform::PlatformStatus FreeRtosFsQueue::push(storage::FsJob job)
{
    if (queue_ == nullptr || xQueueSend(queue_, &job, 0) != pdTRUE) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    return {};
}

// uses-cert: stamp GOLD 8B27-BA56-049F-2C0D
std::optional<storage::FsJob> FreeRtosFsQueue::take(
    core::Delay<core::ms> wait)
{
    const auto ticks = delayTicks(
        static_cast<std::uint32_t>(wait.value()), configTICK_RATE_HZ);
    storage::FsJob job{};
    if (queue_ == nullptr) {
        vTaskDelay(ticks);
        return std::nullopt;
    }
    if (xQueueReceive(queue_, &job, ticks) != pdTRUE) {
        return std::nullopt;
    }
    return job;
}

}  // namespace storage_shell
