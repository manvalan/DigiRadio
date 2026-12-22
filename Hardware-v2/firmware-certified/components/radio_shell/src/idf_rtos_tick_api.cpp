// uses-cert: stamp-file GOLD 3FB3-0965-BFDE-27EE
/// @file
/// FreeRTOS forwarder of the tick seam.

#include "radio_shell/idf_rtos_tick_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace radio_shell {

// uses-cert: stamp GOLD 46E5-C2CF-3BC6-F286
core::Delay<core::ms> IdfRtosTickApi::tickPeriod() const
{
    return core::Delay<core::ms>{portTICK_PERIOD_MS};
}

// uses-cert: stamp GOLD D114-DD49-569A-B530
void IdfRtosTickApi::delayTicks(TickCount ticks)
{
    vTaskDelay(static_cast<TickType_t>(ticks.value()));
}

}  // namespace radio_shell
