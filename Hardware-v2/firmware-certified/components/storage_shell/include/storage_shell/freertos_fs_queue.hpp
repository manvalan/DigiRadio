// uses-cert: stamp-file GOLD D95C-1755-37DA-C59D
/// @file
/// The queue of the fs task over FreeRTOS. Compiled for the target only.
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "storage/fs_job.hpp"

namespace storage_shell {

/// IFsJobQueue on a FreeRTOS queue. It lives as long as the board.
// uses-cert: stamp GOLD 363E-ED02-C94E-C07C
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
