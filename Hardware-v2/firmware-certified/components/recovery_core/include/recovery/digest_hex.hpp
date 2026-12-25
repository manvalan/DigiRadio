// uses-cert: stamp-file GOLD A963-E622-5A39-9AA1
/// @file
/// A SHA-256 digest read from its text.
#pragma once

#include <optional>
#include <string_view>

#include "core/ids.hpp"

namespace recovery {

/// The digest written by exactly 64 lowercase hexadecimal digits.
[[nodiscard]] std::optional<core::Sha256Digest> digestFromHex(
    std::string_view text);

}  // namespace recovery
