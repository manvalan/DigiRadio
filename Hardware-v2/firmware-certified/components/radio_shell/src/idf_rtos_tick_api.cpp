// uses-cert: stamp-file GOLD 44AE-5C15-EAD6-A189
/// @file
/// FreeRTOS forwarder of the tick seam.

#include "radio_shell/idf_rtos_tick_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace radio_shell {

// uses-cert: stamp GOLD A9AC-1925-0101-E8C7
core::Delay<core::ms> IdfRtosTickApi::tickPeriod() const
{
    return core::Delay<core::ms>{portTICK_PERIOD_MS};
}

// uses-cert: stamp GOLD 6B63-DC4C-3664-9F54
void IdfRtosTickApi::delayTicks(TickCount ticks)
{
    vTaskDelay(static_cast<TickType_t>(ticks.value()));
}

}  // namespace radio_shell
