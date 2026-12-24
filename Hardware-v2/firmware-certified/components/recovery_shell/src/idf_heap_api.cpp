// uses-cert: stamp-file GOLD 3716-A084-8CDF-F96C
/// @file
/// PSRAM blocks.

#include "recovery_shell/idf_heap_api.hpp"

#include "esp_heap_caps.h"

namespace recovery_shell {

// uses-cert: stamp GOLD 62DA-749B-677A-926A
std::byte* IdfHeapApi::allocate(std::size_t bytes)
{
    return static_cast<std::byte*>(
        heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM));
}

// uses-cert: stamp GOLD 5A56-6079-A68E-3F23
void IdfHeapApi::release(std::byte* block) noexcept
{
    heap_caps_free(block);
}

}  // namespace recovery_shell
