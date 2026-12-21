// uses-cert: stamp-file GOLD 8A7A-288B-606C-E1F5
/// @file
/// FreeRTOS implementation of the yield seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "storage/yield.hpp"

namespace storage_shell {

/// Sleeps the calling task, so lower priority tasks and the idle task run.
// uses-cert: stamp GOLD 3742-B0C5-346B-7E9E
class IdfYield final : public storage::IYield {
public:
    /// Delays the task by at least one tick, about ms in all.
    void yieldFor(std::uint32_t ms) override;
};

}  // namespace storage_shell
