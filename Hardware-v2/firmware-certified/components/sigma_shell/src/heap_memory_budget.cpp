// uses-cert: stamp-file GOLD 5AB3-EE5D-5751-91E1
/// @file
/// Room left in the ESP-IDF heap.

#include "sigma_shell/heap_memory_budget.hpp"

#include "esp_heap_caps.h"

namespace sigma_shell {

// uses-cert: stamp GOLD 2753-1FEB-6BD5-1FDE
dsp::ByteCount HeapMemoryBudget::largestFreeBlock() const
{
    return dsp::ByteCount{heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)};
}

}  // namespace sigma_shell
