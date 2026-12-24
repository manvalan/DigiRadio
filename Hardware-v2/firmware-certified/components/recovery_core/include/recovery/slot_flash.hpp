// uses-cert: stamp-file GOLD 2A28-15D5-9E6E-2090
/// @file
/// Port to the flash of the slot the recovery image goes to.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "recovery/recovery_constants.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// A place in the slot, counted from its start.
// uses-cert: stamp GOLD 2BBB-39CE-046D-B681
struct SlotOffset {
    /// Bytes before the place.
    core::Size<core::bytes> fromStart;
};

/// A block erased in one operation.
// uses-cert: stamp GOLD 4110-0594-92FE-D0F4
struct EraseChunk {
    /// Bytes of the block.
    core::Size<core::bytes> length = kEraseChunkBytes;
};

/// Why an operation on the slot failed.
enum class SlotFlashError : std::uint8_t { Failed };

/// The slot that is written. The concrete port is bound to one slot and
/// refuses the running one.
// uses-cert: stamp GOLD 9C13-EEF4-9399-5C99
class ISlotFlash {
public:
    /// Nothing, or why the operation failed.
    using Result = std::expected<void, SlotFlashError>;

    /// Lets the concrete port release its resources.
    virtual ~ISlotFlash() = default;

    /// Erases one block.
    [[nodiscard]] virtual Result erase(SlotOffset at, EraseChunk chunk) = 0;

    /// Writes the bytes into an erased place.
    [[nodiscard]] virtual Result write(
        SlotOffset at, std::span<const std::byte> data) = 0;

    /// SHA-256 of the first bytes of the slot, as many as the length says.
    [[nodiscard]] virtual std::expected<core::Sha256Digest, SlotFlashError>
    digest(ImageSize length) const = 0;
};

}  // namespace recovery
