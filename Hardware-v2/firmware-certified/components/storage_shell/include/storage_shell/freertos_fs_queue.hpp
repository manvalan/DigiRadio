// uses-cert: stamp-file GOLD 0268-A64F-6986-13A4
/// @file
/// The queue of the fs task over FreeRTOS. Compiled for the target only.
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "storage/fs_job.hpp"

namespace storage_shell {

/// IFsJobQueue on a FreeRTOS queue. It lives as long as the board.
// uses-cert: stamp GOLD 9F01-1911-9601-35E0
class FreeRtosFsQueue final : public storage::IFsJobQueue {
public:
    /// Creates the queue; without memory every push is refused.
    FreeRtosFsQueue() noexcept;

    [[nodiscard]] platform::PlatformStatus push(storage::FsJob job) override;

    [[nodiscard]] std::optional<storage::FsJob> take(
        core::Delay<core::ms> wait) override;

private:
    QueueHandle_t queue_;
};

}  // namespace storage_shell
