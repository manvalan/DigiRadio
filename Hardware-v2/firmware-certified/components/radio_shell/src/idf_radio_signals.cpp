// uses-cert: stamp-file GOLD E1B9-2266-35B4-CF21
/// @file
/// FreeRTOS forwarder of the signals.

#include "radio_shell/idf_radio_signals.hpp"

#include <utility>

#include "freertos/task.h"

namespace radio_shell {

namespace {

/// The wait in ticks, rounded up.
// uses-cert: stamp GOLD AA58-5145-B4ED-1579
TickType_t ticksOf(core::Delay<core::ms> wait) noexcept
{
    const auto ms = static_cast<std::uint32_t>(wait.value());
    const std::uint32_t whole = ms / portTICK_PERIOD_MS;
    const bool part = ms % portTICK_PERIOD_MS != 0;
    return static_cast<TickType_t>(whole + (part ? 1 : 0));
}

}  // namespace

// uses-cert: stamp GOLD 7AD2-5992-5E27-299C
IdfRadioSignals::IdfRadioSignals() noexcept
{
    work_.handle = xSemaphoreCreateBinaryStatic(&work_.memory);
    for (Signal& each : replies_) {
        each.handle = xSemaphoreCreateBinaryStatic(&each.memory);
    }
}

// uses-cert: stamp GOLD 3025-07C6-937F-1DBD
void IdfRadioSignals::raiseWork()
{
    static_cast<void>(xSemaphoreGive(work_.handle));
}

// uses-cert: stamp GOLD F702-D6DE-81CE-3046
void IdfRadioSignals::waitWork(core::Delay<core::ms> most)
{
    static_cast<void>(xSemaphoreTake(work_.handle, ticksOf(most)));
}

// uses-cert: stamp GOLD 949C-2070-9779-5D4A
void IdfRadioSignals::raiseReply(ReplySlot slot)
{
    static_cast<void>(
        xSemaphoreGive(replies_[std::to_underlying(slot)].handle));
}

// uses-cert: stamp GOLD FFA5-FB4A-9453-C747
void IdfRadioSignals::waitReply(ReplySlot slot, core::Delay<core::ms> most)
{
    static_cast<void>(xSemaphoreTake(
        replies_[std::to_underlying(slot)].handle, ticksOf(most)));
}

}  // namespace radio_shell
