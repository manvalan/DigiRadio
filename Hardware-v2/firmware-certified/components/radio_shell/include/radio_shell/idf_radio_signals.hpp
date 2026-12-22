// uses-cert: stamp-file GOLD 0DE4-0B7C-7492-6F4B
/// @file
/// FreeRTOS implementation of the signal seam. Compiled for the target only.
#pragma once

#include <array>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "radio_shell/mailbox_constants.hpp"
#include "radio_shell/radio_signals.hpp"

namespace radio_shell {

/// Static binary semaphores, one for the work and one per slot.
// uses-cert: stamp GOLD 9B2F-EE25-8C28-1D9D
class IdfRadioSignals final : public IRadioSignals {
public:
    /// Creates the semaphores, all lowered.
    IdfRadioSignals() noexcept;

    /// Gives the work semaphore.
    void raiseWork() override;

    /// Takes the work semaphore.
    void waitWork(radio::WaitMs most) override;

    /// Gives the semaphore of the slot.
    void raiseReply(ReplySlot slot) override;

    /// Takes the semaphore of the slot.
    void waitReply(ReplySlot slot, radio::WaitMs most) override;

private:
    /// A semaphore with its own memory.
    // uses-cert: stamp GOLD 5B94-8953-1016-8DFB
    struct Signal {
        StaticSemaphore_t memory;
        SemaphoreHandle_t handle;
    };

    Signal work_{};
    std::array<Signal, kRadioQueueDepth> replies_{};
};

}  // namespace radio_shell
