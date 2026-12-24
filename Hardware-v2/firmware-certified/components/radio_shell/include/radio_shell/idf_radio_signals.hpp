// uses-cert: stamp-file GOLD E19E-EDD3-941A-BA6C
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
// uses-cert: stamp GOLD B395-C980-9581-B46B
class IdfRadioSignals final : public IRadioSignals {
public:
    /// Creates the semaphores, all lowered.
    IdfRadioSignals() noexcept;

    /// Gives the work semaphore.
    void raiseWork() override;

    /// Takes the work semaphore.
    void waitWork(core::Delay<core::ms> most) override;

    /// Gives the semaphore of the slot.
    void raiseReply(ReplySlot slot) override;

    /// Takes the semaphore of the slot.
    void waitReply(ReplySlot slot, core::Delay<core::ms> most) override;

private:
    /// A semaphore with its own memory.
    // uses-cert: stamp GOLD 0CA3-EFE4-2B7A-8836
    struct Signal {
        StaticSemaphore_t memory;
        SemaphoreHandle_t handle;
    };

    Signal work_{};
    std::array<Signal, kRadioQueueDepth> replies_{};
};

}  // namespace radio_shell
