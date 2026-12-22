// uses-cert: stamp-file GOLD CD4D-8373-B67A-2085
/// @file
/// FreeRTOS implementation of the work signal. Compiled for the target only.
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "net_shell/work_signal.hpp"

namespace net_shell {

/// A static binary semaphore.
// uses-cert: stamp GOLD E6DE-A272-5BC2-0E1F
class IdfWorkSignal final : public IWorkSignal {
public:
    /// Creates the semaphore, lowered.
    IdfWorkSignal() noexcept;

    /// Gives the semaphore.
    void raise() override;

    /// Takes the semaphore, waiting as long as it takes.
    void wait() override;

private:
    StaticSemaphore_t memory_{};
    SemaphoreHandle_t handle_;
};

}  // namespace net_shell
