// uses-cert: stamp-file GOLD 87FE-AC0B-0F99-0234
/// @file
/// The heap seam over the capability heap of ESP-IDF. Target only.
#pragma once

#include "recovery_shell/esp_heap_api.hpp"

namespace recovery_shell {

/// heap_caps_malloc in external RAM.
// uses-cert: stamp GOLD 24E5-23A6-7470-FCDB
class IdfHeapApi final : public IEspHeapApi {
public:
    /// A block of PSRAM, or nullptr.
    [[nodiscard]] std::byte* allocate(std::size_t bytes) override;

    /// heap_caps_free.
    void release(std::byte* block) noexcept override;
};

}  // namespace recovery_shell
