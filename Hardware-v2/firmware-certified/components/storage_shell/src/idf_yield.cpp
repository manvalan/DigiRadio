// uses-cert: stamp-file GOLD D263-688E-8A54-E56C
/// @file
/// Yield forwarder.

#include "storage_shell/idf_yield.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "storage_shell/delay_ticks.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 0E78-1D49-8253-BC32
void IdfYield::yieldFor(std::uint32_t ms)
{
    vTaskDelay(delayTicks(ms, configTICK_RATE_HZ));
}

}  // namespace storage_shell
