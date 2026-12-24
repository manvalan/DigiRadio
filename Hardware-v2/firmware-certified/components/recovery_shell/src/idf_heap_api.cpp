// uses-cert: stamp-file GOLD 8ACD-DD7E-8A59-B443
/// @file
/// PSRAM blocks.

#include "recovery_shell/idf_heap_api.hpp"

#include "esp_heap_caps.h"

namespace recovery_shell {

// uses-cert: stamp GOLD 8679-4566-B734-81EC
std::byte* IdfHeapApi::allocate(std::size_t bytes)
{
    return static_cast<std::byte*>(
        heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM));
}

// uses-cert: stamp GOLD 1F1F-6659-496B-B571
void IdfHeapApi::release(std::byte* block) noexcept
{
    heap_caps_free(block);
}

}  // namespace recovery_shell
