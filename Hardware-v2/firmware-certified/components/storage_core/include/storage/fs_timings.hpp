// uses-cert: stamp-file GOLD EA35-063F-A409-9C8C
/// @file
/// What was measured of the filesystem. A measure that never happened has no
/// value, which is not the same as zero.
#pragma once

#include <optional>

#include "core/quantity.hpp"

namespace storage {

/// Durations of this boot.
// uses-cert: stamp GOLD 5793-AFD8-BDF6-32A8
struct FsTimings {
    /// The last format that completed: every erase and the empty volume.
    std::optional<core::Delay<core::ms>> format;
    /// The longest erase of one block.
    std::optional<core::Delay<core::ms>> blockMax;
    /// The last stretch from the last erased block to the published result.
    std::optional<core::Delay<core::ms>> tail;
    /// The last mount of the library, also a failed one.
    std::optional<core::Delay<core::ms>> mount;
};

}  // namespace storage
