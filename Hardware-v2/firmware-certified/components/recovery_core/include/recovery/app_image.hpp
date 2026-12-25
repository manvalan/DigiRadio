// uses-cert: stamp-file GOLD F7AF-7110-2A52-136E
/// @file
/// The digest an ESP-IDF application image carries at its end.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "core/ids.hpp"

namespace recovery {

/// The digest appended to an image and the bytes it speaks for.
// uses-cert: stamp GOLD ED64-B9B7-6368-A089
struct AppendedDigest {
    /// The digest as it is stored: the one esp_partition_get_sha256 gives.
    core::Sha256Digest stored;
    /// Bytes before the digest.
    std::size_t covered;
};

/// The appended digest, if the header says there is one and it starts right
/// after the segments, at the next edge, and ends the bytes.
[[nodiscard]] std::optional<AppendedDigest> appendedDigestOf(
    std::span<const std::byte> image);

}  // namespace recovery
