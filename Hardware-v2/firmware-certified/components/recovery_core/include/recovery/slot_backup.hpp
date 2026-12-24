// uses-cert: stamp-file GOLD D2AE-6064-19A8-1478
/// @file
/// Port to the memory that keeps the image a slot held before it is erased.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "core/ids.hpp"

namespace recovery {

/// The bytes of an image and the digest of the file they are.
// uses-cert: stamp GOLD AE40-8D3A-F7D1-CB35
struct SlotImage {
    /// The file.
    std::span<const std::byte> bytes;
    /// SHA-256 of the file.
    core::Sha256Digest fileDigest;
};

/// A buffer in memory, apart from the one of the download. A restart empties
/// it.
// uses-cert: stamp GOLD 3026-CA74-6CCD-979B
class ISlotBackup {
public:
    /// Lets the concrete buffer release its resources.
    virtual ~ISlotBackup() = default;

    /// Room of that size in place of what was kept, if there is any.
    virtual void reserve(std::size_t bytes) = 0;

    /// The room reserved last, empty when there is none.
    [[nodiscard]] virtual std::span<std::byte> room() const = 0;

    /// The room reserved holds the file of this digest.
    virtual void keep(const core::Sha256Digest& fileDigest) = 0;

    /// The file kept, valid until reserve() or discard().
    [[nodiscard]] virtual std::optional<SlotImage> kept() const = 0;

    /// Frees the buffer.
    virtual void discard() = 0;
};

}  // namespace recovery
