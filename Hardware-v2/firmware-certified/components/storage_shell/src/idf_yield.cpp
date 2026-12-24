// uses-cert: stamp-file GOLD 5BCB-62B6-47BB-BFED
/// @file
/// Yield forwarder.

#include "storage_shell/idf_yield.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "storage_shell/delay_ticks.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 91EE-4EC2-519E-CEEF
void IdfYield::yieldFor(std::uint32_t ms)
{
    vTaskDelay(delayTicks(ms, configTICK_RATE_HZ));
}

}  // namespace storage_shell
