// uses-cert: stamp-file GOLD 156A-B948-8216-5CDD
/// @file
/// Seam over the heap of the external RAM.
#pragma once

#include <cstddef>

namespace recovery_shell {

/// Blocks of PSRAM.
// uses-cert: stamp GOLD 6EFE-947B-67B3-A1C2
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
