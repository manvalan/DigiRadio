// uses-cert: stamp-file GOLD 1880-A2FF-ABD5-2556
/// @file
/// The external RAM of the board.

#include "radio_shell/idf_psram_heap.hpp"

#include "esp_heap_caps.h"

namespace radio_shell {

// uses-cert: stamp GOLD F969-7CA7-F327-5916
std::span<std::byte> IdfPsramHeap::allocate(core::Size<core::bytes> size)
{
    const auto bytes = static_cast<std::size_t>(size.value());
    void* block = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    if (block == nullptr) {
        return {};
    }
    return {static_cast<std::byte*>(block), bytes};
}

// uses-cert: stamp GOLD F263-BD94-99F9-4933
void IdfPsramHeap::release(std::span<std::byte> block)
{
    heap_caps_free(block.data());
}

}  // namespace radio_shell
