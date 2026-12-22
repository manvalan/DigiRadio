// uses-cert: stamp-file GOLD CB66-0EE2-73AA-CFE1
/// @file
/// The external RAM of the board.

#include "radio_shell/idf_psram_heap.hpp"

#include "esp_heap_caps.h"

namespace radio_shell {

// uses-cert: stamp GOLD 5592-CED4-4FF3-1042
std::span<std::byte> IdfPsramHeap::allocate(core::Size<core::bytes> size)
{
    const auto bytes = static_cast<std::size_t>(size.value());
    void* block = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    if (block == nullptr) {
        return {};
    }
    return {static_cast<std::byte*>(block), bytes};
}

// uses-cert: stamp GOLD 5174-4AD0-3251-0ACD
void IdfPsramHeap::release(std::span<std::byte> block)
{
    heap_caps_free(block.data());
}

}  // namespace radio_shell
