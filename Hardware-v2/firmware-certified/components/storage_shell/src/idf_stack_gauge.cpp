// uses-cert: stamp-file GOLD 7A2D-D7FA-C53B-132B
/// @file
/// Stack high-water forwarder.
#include "storage_shell/idf_stack_gauge.hpp"

#include <cstddef>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace storage_shell {

// uses-cert: stamp GOLD C8D6-CD7E-36B6-38E1
core::Size<core::bytes> IdfStackGauge::ownLeastFree() const
{
    // The kernel counts in units of the stack type.
    const std::size_t units = uxTaskGetStackHighWaterMark(nullptr);
    return core::Size<core::bytes>{
        static_cast<core::bytes::Rep>(units * sizeof(StackType_t))};
}

}  // namespace storage_shell
