// uses-cert: stamp-file GOLD 845A-B027-2AE8-B709
/// @file
/// FreeRTOS implementation of the yield seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "storage/yield.hpp"

namespace storage_shell {

/// Sleeps the calling task, so lower priority tasks and the idle task run.
// uses-cert: stamp GOLD 3594-4C4D-75C2-DB75
class IdfYield final : public storage::IYield {
public:
    /// Delays the task by at least one tick, about ms in all.
    void yieldFor(std::uint32_t ms) override;
};

}  // namespace storage_shell
