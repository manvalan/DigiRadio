// uses-cert: stamp-file GOLD E2C4-A8D5-2327-BEA3
/// @file
/// Seam over the heap of the external RAM.
#pragma once

#include <cstddef>

namespace recovery_shell {

/// Blocks of PSRAM.
// uses-cert: stamp GOLD 1278-3B0C-05A7-2AE5
class IEspHeapApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspHeapApi() = default;

    /// A block of that many bytes, or nullptr when there is no room.
    [[nodiscard]] virtual std::byte* allocate(std::size_t bytes) = 0;

    /// Gives a block of allocate() back.
    virtual void release(std::byte* block) noexcept = 0;
};

}  // namespace recovery_shell
