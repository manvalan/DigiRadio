// uses-cert: stamp-file GOLD 5147-3D38-4A70-8B48
/// @file
/// FreeRTOS forwarder of the signals.

#include "radio_shell/idf_radio_signals.hpp"

#include <utility>

#include "freertos/task.h"

namespace radio_shell {

namespace {

/// The wait in ticks, rounded up.
// uses-cert: stamp GOLD 54BA-3656-E473-964E
TickType_t ticksOf(radio::WaitMs wait) noexcept
{
    const std::uint32_t whole = wait.count / portTICK_PERIOD_MS;
    const bool part = wait.count % portTICK_PERIOD_MS != 0;
    return static_cast<TickType_t>(whole + (part ? 1 : 0));
}

}  // namespace

// uses-cert: stamp GOLD FFB3-8874-7628-E3B3
IdfRadioSignals::IdfRadioSignals() noexcept
{
    work_.handle = xSemaphoreCreateBinaryStatic(&work_.memory);
    for (Signal& each : replies_) {
        each.handle = xSemaphoreCreateBinaryStatic(&each.memory);
    }
}

// uses-cert: stamp GOLD 6AE5-D499-850E-AF7F
void IdfRadioSignals::raiseWork()
{
    static_cast<void>(xSemaphoreGive(work_.handle));
}

// uses-cert: stamp GOLD 3E76-8C59-BA44-61B6
void IdfRadioSignals::waitWork(radio::WaitMs most)
{
    static_cast<void>(xSemaphoreTake(work_.handle, ticksOf(most)));
}

// uses-cert: stamp GOLD BF3C-6CFC-958A-8755
void IdfRadioSignals::raiseReply(ReplySlot slot)
{
    static_cast<void>(
        xSemaphoreGive(replies_[std::to_underlying(slot)].handle));
}

// uses-cert: stamp GOLD E98C-600F-4073-A9B5
void IdfRadioSignals::waitReply(ReplySlot slot, radio::WaitMs most)
{
    static_cast<void>(xSemaphoreTake(
        replies_[std::to_underlying(slot)].handle, ticksOf(most)));
}

}  // namespace radio_shell
