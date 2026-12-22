// uses-cert: stamp-file GOLD 0555-D6AE-CB28-D913
/// @file
/// FreeRTOS forwarder of the tick seam.

#include "radio_shell/idf_rtos_tick_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace radio_shell {

// uses-cert: stamp GOLD 424F-21B1-40A0-FECF
std::uint32_t IdfRtosTickApi::tickPeriodMs() const
{
    return portTICK_PERIOD_MS;
}

// uses-cert: stamp GOLD 18CC-ED59-873B-AECE
void IdfRtosTickApi::delayTicks(std::uint32_t ticks)
{
    vTaskDelay(static_cast<TickType_t>(ticks));
}

}  // namespace radio_shell
