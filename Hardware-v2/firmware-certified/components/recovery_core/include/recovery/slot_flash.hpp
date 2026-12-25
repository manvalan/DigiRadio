// uses-cert: stamp-file GOLD 343D-C727-DC60-601F
/// @file
/// Port to the flash of the slot the recovery image goes to.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "recovery/recovery_constants.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/recovery_target.hpp"

namespace recovery {

/// A place in the slot, counted from its start.
// uses-cert: stamp GOLD 7C97-FC9D-6619-38D3
struct SlotOffset {
    /// Bytes before the place.
    core::Size<core::bytes> fromStart;
};

/// A block erased in one operation.
// uses-cert: stamp GOLD B026-0D6C-B888-2710
struct EraseChunk {
    /// Bytes of the block.
    core::Size<core::bytes> length = kEraseChunkBytes;
};

/// Why an operation on the slot failed.
enum class SlotFlashError : std::uint8_t { Failed };

/// The slot that is written. The concrete port is bound to one slot and
/// refuses the running one, and any change until it is told the slot the
/// rule named.
// uses-cert: stamp GOLD E504-3E75-2487-2772
class ISlotFlash {
public:
    /// Nothing, or why the operation failed.
    using Result = std::expected<void, SlotFlashError>;

    /// Lets the concrete port release its resources.
    virtual ~ISlotFlash() = default;

    /// The slot RecoveryTarget named, or none when it refused.
    virtual void aim(const std::optional<RecoverySlot>& slot) = 0;

    /// Erases one block.
    [[nodiscard]] virtual Result erase(SlotOffset at, EraseChunk chunk) = 0;

    /// Writes the bytes into an erased place.
    [[nodiscard]] virtual Result write(
        SlotOffset at, std::span<const std::byte> data) = 0;

    /// Fills the buffer with the bytes at that place.
    [[nodiscard]] virtual Result read(SlotOffset at,
                                      std::span<std::byte> into) const = 0;

    /// SHA-256 of the first bytes of the slot, as many as the length says:
    /// the digest of the file, byte for byte.
    [[nodiscard]] virtual std::expected<core::Sha256Digest, SlotFlashError>
    fileDigest(ImageSize length) const = 0;

    /// The digest of the image in the slot as esp_partition_get_sha256
    /// gives it: the one appended to the image.
    [[nodiscard]] virtual std::expected<core::Sha256Digest, SlotFlashError>
    imageDigest() const = 0;
};

}  // namespace recovery
