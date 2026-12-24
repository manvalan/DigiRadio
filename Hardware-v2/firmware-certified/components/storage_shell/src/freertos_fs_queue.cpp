// uses-cert: stamp-file GOLD 22A8-D5CD-5261-71C5
/// @file
/// Push and take of the fs jobs.
#include "storage_shell/freertos_fs_queue.hpp"

#include "freertos/task.h"
#include "storage_shell/delay_ticks.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 381B-7BBE-B314-E177
FreeRtosFsQueue::FreeRtosFsQueue() noexcept
    : queue_{xQueueCreate(kFsQueueLength, sizeof(storage::FsJob))}
{
}

// uses-cert: stamp GOLD 270B-D73C-F816-0BEF
platform::PlatformStatus FreeRtosFsQueue::push(storage::FsJob job)
{
    if (queue_ == nullptr || xQueueSend(queue_, &job, 0) != pdTRUE) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    return {};
}

// uses-cert: stamp GOLD 2D8B-5099-03BB-9F24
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
