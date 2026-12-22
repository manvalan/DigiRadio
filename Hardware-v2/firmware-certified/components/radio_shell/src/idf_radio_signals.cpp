// uses-cert: stamp-file GOLD 6FD1-7E7E-D3C6-B1E0
/// @file
/// FreeRTOS forwarder of the signals.

#include "radio_shell/idf_radio_signals.hpp"

#include <utility>

#include "freertos/task.h"

namespace radio_shell {

namespace {

/// The wait in ticks, rounded up.
// uses-cert: stamp GOLD FFDD-0D7E-CDA5-0559
TickType_t ticksOf(core::Delay<core::ms> wait) noexcept
{
    const auto ms = static_cast<std::uint32_t>(wait.value());
    const std::uint32_t whole = ms / portTICK_PERIOD_MS;
    const bool part = ms % portTICK_PERIOD_MS != 0;
    return static_cast<TickType_t>(whole + (part ? 1 : 0));
}

}  // namespace

// uses-cert: stamp GOLD 054E-7991-FB34-1D67
IdfRadioSignals::IdfRadioSignals() noexcept
{
    work_.handle = xSemaphoreCreateBinaryStatic(&work_.memory);
    for (Signal& each : replies_) {
        each.handle = xSemaphoreCreateBinaryStatic(&each.memory);
    }
}

// uses-cert: stamp GOLD 379C-5D4C-0397-A4C3
void IdfRadioSignals::raiseWork()
{
    static_cast<void>(xSemaphoreGive(work_.handle));
}

// uses-cert: stamp GOLD DE72-2FF6-5E5E-EE87
void IdfRadioSignals::waitWork(core::Delay<core::ms> most)
{
    static_cast<void>(xSemaphoreTake(work_.handle, ticksOf(most)));
}

// uses-cert: stamp GOLD 7336-52FF-5266-5869
void IdfRadioSignals::raiseReply(ReplySlot slot)
{
    static_cast<void>(
        xSemaphoreGive(replies_[std::to_underlying(slot)].handle));
}

// uses-cert: stamp GOLD C39B-CE91-4F33-C2BC
void IdfRadioSignals::waitReply(ReplySlot slot, core::Delay<core::ms> most)
{
    static_cast<void>(xSemaphoreTake(
        replies_[std::to_underlying(slot)].handle, ticksOf(most)));
}

}  // namespace radio_shell
