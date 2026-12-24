// uses-cert: stamp-file GOLD BE44-3BFE-2585-B4BD
/// @file
/// Port to the SHA-256 of a block of memory.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "core/ids.hpp"

namespace recovery {

/// The SHA-256 of bytes in memory.
// uses-cert: stamp GOLD 22F9-CA51-5A04-8CBD
class ISha256 {
public:
    /// Lets the concrete hasher release its resources.
    virtual ~ISha256() = default;

    /// The digest of the bytes, or nothing if it could not be computed.
    [[nodiscard]] virtual std::optional<core::Sha256Digest> of(
        std::span<const std::byte> data) const = 0;
};

}  // namespace recovery
