// uses-cert: stamp-file GOLD 7D2E-F9D6-A585-AF91
/// @file
/// Room left in the ESP-IDF heap.

#include "sigma_shell/heap_memory_budget.hpp"

#include "esp_heap_caps.h"

namespace sigma_shell {

// uses-cert: stamp GOLD 9B85-B66C-FA34-36D4
dsp::ByteCount HeapMemoryBudget::largestFreeBlock() const
{
    return dsp::ByteCount{heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)};
}

}  // namespace sigma_shell
